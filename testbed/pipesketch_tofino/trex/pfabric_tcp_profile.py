"""Finite, size-tagged TCP workload launched together as one burst.
"""

import argparse
import bisect
import csv
import math
import os
import random

from trex.astf.api import (
    ASTFAssociationRule, ASTFGlobalInfo, ASTFIPGen, ASTFIPGenDist,
    ASTFIPGenGlobal, ASTFProfile, ASTFProgram, ASTFTCPClientTemplate,
    ASTFTCPServerTemplate, ASTFTemplate,
)


TCP_CUBIC = 1
DEFAULT_CDF = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                           'datasets', 'cdf_websearch.csv')
# Retain the existing supported flow-count range.
MAX_FLOWS = 32767
# High per-template CPS launches the one-shot TCP flows as close together as
# TRex and the hardware allow. There is no per-flow arrival delay.
FLOW_CPS = 1_000_000


def load_cdf(path):
    """Read a piecewise-linear CDF whose sizes are integer payload bytes."""
    sizes, probabilities = [], []
    with open(path, newline='') as source:
        reader = csv.DictReader(source)
        if not reader.fieldnames or not {'flow_size', 'cdf'} <= set(reader.fieldnames):
            raise ValueError('CDF must have flow_size,cdf columns')
        for line, row in enumerate(reader, 2):
            try:
                size, probability = int(row['flow_size']), float(row['cdf'])
            except (TypeError, ValueError):
                raise ValueError('invalid CDF entry at line {}'.format(line))
            if size <= 0 or not math.isfinite(probability) or not 0 <= probability <= 1:
                raise ValueError('invalid CDF size or probability at line {}'.format(line))
            if sizes and (size <= sizes[-1] or probability < probabilities[-1]):
                raise ValueError('CDF sizes must increase and probabilities must not decrease')
            sizes.append(size)
            probabilities.append(probability)
    if not sizes or probabilities[-1] != 1.0:
        raise ValueError('CDF must be nonempty and end at probability 1.0')
    return sizes, probabilities


def sample_size(sizes, probabilities, rng):
    """Inverse-CDF sampling, interpolating between adjacent CDF points."""
    u = rng.random()
    right = bisect.bisect_right(probabilities, u)
    if right == 0:
        return sizes[0]
    fraction = ((u - probabilities[right - 1]) /
                (probabilities[right] - probabilities[right - 1]))
    return int(round(sizes[right - 1] + fraction * (sizes[right] - sizes[right - 1])))


def size_to_port(size_bytes, kb_bytes):
    port = (size_bytes + kb_bytes - 1) // kb_bytes
    if not 1 <= port <= 65535:
        raise ValueError('flow size {} bytes cannot fit in a 16-bit size tag '
                         'with {} bytes per KB'.format(size_bytes, kb_bytes))
    return port


def flow_ip(prefix, flow_id):
    # Same mapping as the original profile: ID 257 -> 16/48.0.1.1.
    return '{}.0.{}.{}'.format(prefix, flow_id // 256, flow_id % 256)


class Prof1:
    def create_profile(self, flow_num=100, size=None, loop=1, mss=1460, win=64,
                       cdf=DEFAULT_CDF, seed=None,
                       kb_bytes=1024, flow_manifest=None):
        if not 1 <= flow_num <= MAX_FLOWS:
            raise ValueError('flow_num must be between 1 and {}'.format(MAX_FLOWS))
        if not 10 <= mss <= 9216:
            raise ValueError('mss must be between 10 and 9216 bytes (TRex limit)')
        if not 1 <= win <= 1048576:
            raise ValueError('win must be between 1 and 1048576 KiB (TRex limit)')
        if kb_bytes not in (1000, 1024):
            raise ValueError('kb_bytes must be 1000 or 1024')
        if loop < 1 or (size is not None and size < 1):
            raise ValueError('size and loop must be positive')
        if size is None and loop != 1:
            raise ValueError('--loop requires --size; CDF samples are whole-flow sizes')

        if size is None:
            sizes, probabilities = load_cdf(cdf)
            size_to_port(sizes[-1], kb_bytes)
        else:
            fixed_bytes = size * 1024 * loop
            size_to_port(fixed_bytes, kb_bytes)

        size_rng = random.Random(seed)
        self.flow_specs = []
        for flow_id in range(1, flow_num + 1):
            size_bytes = (sample_size(sizes, probabilities, size_rng)
                          if size is None else fixed_bytes)
            self.flow_specs.append(dict(
                flow_id=flow_id, client_ip=flow_ip(16, flow_id),
                server_ip=flow_ip(48, flow_id), size_bytes=size_bytes,
                server_port=size_to_port(size_bytes, kb_bytes),
                # Retain the manifest column: zero means no requested delay,
                # not that every SYN has exactly the same wire timestamp.
                arrival_usec=0,
            ))

        info = ASTFGlobalInfo()
        info.tcp.cc_algo = TCP_CUBIC
        info.tcp.mss = mss
        info.tcp.initwnd = 2
        info.tcp.rxbufsize = win * 1024
        info.tcp.txbufsize = win * 1024
        templates = []
        for flow in self.flow_specs:
            ip_gen = ASTFIPGen(
                glob=ASTFIPGenGlobal(ip_offset='1.0.0.0'),
                dist_client=ASTFIPGenDist(ip_range=[flow['client_ip']] * 2, distribution='seq'),
                dist_server=ASTFIPGenDist(ip_range=[flow['server_ip']] * 2, distribution='seq'),
            )
            assoc = ASTFAssociationRule(port=flow['server_port'],
                                        ip_start=flow['server_ip'], ip_end=flow['server_ip'])
            name = 'flow_{}'.format(flow['flow_id'])
            prog_c = ASTFProgram()
            # Virtual buffer avoids constructing a multi-MB string in Python.
            prog_c.send('*', size=flow['size_bytes'])
            prog_s = ASTFProgram()
            prog_s.recv(flow['size_bytes'])
            templates.append(ASTFTemplate(
                client_template=ASTFTCPClientTemplate(
                    program=prog_c, ip_gen=ip_gen, port=flow['server_port'],
                    cps=FLOW_CPS, limit=1, cont=False),
                server_template=ASTFTCPServerTemplate(program=prog_s, assoc=assoc),
                tg_name=name,
            ))

        profile = ASTFProfile(default_ip_gen=ip_gen, templates=templates,
                              default_c_glob_info=info, default_s_glob_info=info)
        if flow_manifest:
            with open(flow_manifest, 'w', newline='') as output:
                writer = csv.DictWriter(output, fieldnames=list(self.flow_specs[0]))
                writer.writeheader()
                writer.writerows(self.flow_specs)
        return profile

    def get_profile(self, tunables, **kwargs):
        parser = argparse.ArgumentParser(
            description=__doc__, formatter_class=argparse.ArgumentDefaultsHelpFormatter)
        parser.add_argument('--flow_num', type=int, default=100, help='number of TCP flows')
        parser.add_argument('--cdf', default=DEFAULT_CDF, help='flow-size CDF CSV (bytes)')
        parser.add_argument('--seed', type=int, default=None, help='reproducible flow-size samples')
        parser.add_argument('--kb_bytes', type=int, choices=(1000, 1024), default=1024,
                            help='bytes per KB used for the TCP port size tag')
        parser.add_argument('--size', type=int, default=None,
                            help='optional fixed chunk size in KiB; overrides CDF sampling')
        parser.add_argument('--loop', type=int, default=1,
                            help='fixed-size multiplier, only with --size')
        parser.add_argument('--win', type=int, default=64, help='TCP buffer size in KiB')
        parser.add_argument('--mss', type=int, default=1460, help='TCP MSS in bytes')
        parser.add_argument('--flow_manifest', default=None,
                            help='optional output CSV of IDs, IPs, bytes, tags and zero arrival delays')
        args = parser.parse_args(tunables)
        try:
            return self.create_profile(**vars(args))
        except (ValueError, OSError) as error:
            parser.error(str(error))


def register():
    return Prof1()

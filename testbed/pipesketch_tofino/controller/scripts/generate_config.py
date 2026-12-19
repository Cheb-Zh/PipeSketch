#!/usr/bin/env python3
"""Generate PipeSketch table configs (offline by default).

Includes DDSketch and queue priorities. Optional --queue-map-from-switch reads
the current queue mapping through BFRT. Registers and counters are omitted.
"""
import argparse
import ipaddress
import json
import re
import sys
from pathlib import Path

CONTROLLER_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(CONTROLLER_DIR))
from ddsketch import DDSketchTofinoTheor

NUM_QUEUES = 8  # NUM_QUEUE_PER_PORT in p4_src/common/types.p4
DDSKETCH_TABLES = (
    "pipe.Ingress.tbl_mssb_position",
    "pipe.Ingress.tbl_set_fractional_residual_bits_step_1",
    "pipe.Ingress.tbl_bucket_index_offset",
)
QUEUE_SCHED_TABLE = "tf1.tm.queue.sched_cfg"


def sketch_for_pipeline():
    """Check the explicit constants of the included, specialized P4 source."""
    text = (CONTROLLER_DIR.parent / "p4_src/common/types.p4").read_text()
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)
    defines = {key: int(value) for key, value in re.findall(r"#define\s+(\w+)\s+(\d+)\b", text)}
    expected = {"DATA_VALUE_WIDTH": 32, "FACTOR_A_VALUE": 32,
                "FRACTIONAL_BIT_WIDTH": 6, "BUCKET_NUM": 1026, "NUM_QUEUE_PER_PORT": 8}
    if any(defines.get(key) != value for key, value in expected.items()):
        raise ValueError(f"Generator requires the included P4 constants: {expected}")
    sketch = DDSketchTofinoTheor(32, 32, 1)
    if sketch.compute_bucket_number() != defines["BUCKET_NUM"] or sketch.get_fractional_bit_size() != 6:
        raise ValueError("DDSketch parameters disagree with P4")
    return sketch


def entry(keys, data, action=None):
    result = {"keys": keys, "data": data}
    if action is not None:
        result["action"] = action
    return result


def table(entries, operation="upsert", order=50, enabled=True, description=None):
    result = {"operation": operation, "pipe_id": "all", "order": order,
              "enabled": enabled, "entries": entries}
    if description:
        result["description"] = description
    return result


def queue_priority_config(dst_port, queue_mapping=None):
    """Map logical queues 0..7 to physical queues and priorities 7..0.

    With no mapping, assume SDE Tofino defaults: four ports per group, eight
    queues per port. A live tf1.tm.port.cfg row handles custom queue carving.
    """
    if type(dst_port) is not int or not 0 <= dst_port < 512 or dst_port % 128 >= 72:
        raise ValueError("Destination must be a Tofino 1 device port (pipe 0..3, local port 0..71)")
    pipe_id, local_port = divmod(dst_port, 128)
    if queue_mapping is None:
        pg_id = local_port // 4
        queues = list(range((local_port % 4) * 8, (local_port % 4 + 1) * 8))
        source = "Assumes default Tofino mapping (8 queues/port); use --queue-map-from-switch for current mapping."
    else:
        if not isinstance(queue_mapping, dict):
            raise ValueError("Queue mapping must be a tf1.tm.port.cfg data object")
        pg_id = queue_mapping.get("pg_id")
        queues = queue_mapping.get("egress_qid_queues")
        count = queue_mapping.get("port_queues_count")
        if type(count) is not int or not NUM_QUEUES <= count <= 32:
            raise ValueError("Destination port must have 8..32 physical queues")
        if not isinstance(queues, list) or len(queues) < NUM_QUEUES:
            raise ValueError("egress_qid_queues must contain at least eight queue mappings")
        queues = queues[:NUM_QUEUES]
        source = "Uses tf1.tm.port.cfg mapping read from the switch; regenerate if queue carving changes."
    if type(pg_id) is not int or not 0 <= pg_id < 18:
        raise ValueError("pg_id must be an integer in 0..17")
    if any(type(q) is not int or not 0 <= q < 32 for q in queues) or len(set(queues)) != NUM_QUEUES:
        raise ValueError("Logical queues 0..7 must map to eight distinct physical queues in 0..31")
    spec = table([
        entry({"pg_id": pg_id, "pg_queue": physical},
              {"max_priority": str(7 - logical), "min_priority": str(7 - logical)})
        for logical, physical in enumerate(queues)
    ], "mod", 40, description=f"Device port {dst_port}: logical queue 0 highest, queue 7 lowest. {source}")
    spec["pipe_id"] = pipe_id
    return spec


def read_queue_mapping(dst_port, **connection):
    """Read current TM mapping only; never configure the switch during generation."""
    from pipesketch_controller import PipesketchController, client
    controller = PipesketchController(**connection)
    try:
        port_cfg = controller.table("tf1.tm.port.cfg")
        key = port_cfg.make_key([client.KeyTuple("dev_port", dst_port)])
        rows = list(port_cfg.entry_get(controller.target(), [key], {"from_hw": True}))
        if len(rows) != 1 or rows[0][1].to_dict()["dev_port"]["value"] != dst_port:
            raise ValueError("Expected exactly one TM port configuration for the destination")
        mapping = rows[0][0].to_dict()
        queue_priority_config(dst_port, mapping)  # Validate before writing any files.
        return mapping
    finally:
        controller.teardown()


def build_configs(src_port=12, dst_port=13, speed="BF_SPEED_10G",
                  fec="BF_FEC_TYP_NONE", port_operation="add",
                  shaping_rate_kbps=1000000, burst_bytes=16384,
                  tcp_src="16.0.0.0/8", tcp_flags=(16, 24), queue_mapping=None):
    """Return separate port and P4 configs using real BFRT names."""
    for port in (src_port, dst_port):
        if isinstance(port, bool) or not isinstance(port, int) or not 0 <= port < 512:
            raise ValueError("Device ports must be integers in 0..511")
    if src_port == dst_port:
        raise ValueError("Source and destination ports must differ")
    if port_operation not in ("add", "mod"):
        raise ValueError("Port operation must be add or mod")
    for value in (shaping_rate_kbps, burst_bytes):
        if isinstance(value, bool) or not isinstance(value, int) or not 0 < value < 2**32:
            raise ValueError("Shaping rate and burst must be positive unsigned 32-bit integers")
    network = ipaddress.IPv4Network(tcp_src, strict=True)
    flags = list(tcp_flags)
    if not flags or len(flags) > 10 or len(set(flags)) != len(flags):
        raise ValueError("Provide 1..10 distinct TCP flag values")
    if any(isinstance(f, bool) or not isinstance(f, int) or not 0 <= f <= 255 for f in flags):
        raise ValueError("TCP flags must be integers in 0..255")
    ports = {
        "$PORT": table([
            entry({"$DEV_PORT": port}, {"$SPEED": speed, "$FEC": fec,
                  "$AUTO_NEGOTIATION": "PM_AN_DEFAULT", "$PORT_ENABLE": True})
            for port in (src_port, dst_port)
        ], port_operation, 10, description="Use add for new ports or mod for existing ports; choose speed/FEC for your links."),
        "tf1.tm.port.sched_shaping": table([
            entry({"dev_port": dst_port}, {"unit": "BPS", "provisioning": "UPPER",
                  "max_rate": shaping_rate_kbps, "max_burst_size": burst_bytes})
        ], "mod", 20, description="BPS means Kbit/s for max_rate and bytes for max_burst_size."),
        "tf1.tm.port.sched_cfg": table([
            entry({"dev_port": dst_port}, {"max_rate_enable": True})
        ], "mod", 30),
        QUEUE_SCHED_TABLE: queue_priority_config(dst_port, queue_mapping),
    }
    pipeline = {
        "pipe.Ingress.tbl_l1_forward": table([
            entry({"ig_intr_md.ingress_port": a}, {"port": b}, "Ingress.act_send")
            for a, b in ((src_port, dst_port), (dst_port, src_port))
        ]),
        "pipe.Ingress.tbl_check_tcp_prio_valid": table([
            entry({"hdr.ipv4.src_addr": {"value": str(network.network_address), "prefix_len": network.prefixlen},
                   "hdr.tcp.flags": flag}, {}, "Ingress.act_set_meta_prio_tcp")
            for flag in flags
        ]),
        "pipe.Ingress.tbl_set_qid": table([
            entry({f"meta.enqueue_flags.enqueue_{j}": int(qid >= j) for j in range(NUM_QUEUES)},
                  {"qid": qid}, "Ingress.act_set_qid")
            for qid in range(NUM_QUEUES)
        ], description="Ascending-bound mapping from the remote controller. Zero default bounds select queue 7 for priority-classified packets."),
    }
    for set_id in (1, 2):
        pipeline[f"pipe.Egress.tbl_update_queue_depth_meta_{set_id}"] = table([
            entry({"meta.logical_qid": qid}, {}, f"Egress.act_update_queue_depth_meta_{qid}_{set_id}")
            for qid in range(NUM_QUEUES)
        ])
    sketch = sketch_for_pipeline()
    width = sketch._N
    lookup = sketch.create_index_lookup_table()
    pipeline[DDSKETCH_TABLES[0]] = table([
        entry({"meta.data_value": {"value": 1 << bit, "prefix_len": width - bit}},
              {"mssb_position": bit}, "Ingress.act_set_mssb_position")
        for bit in range(width)
    ])
    pipeline[DDSKETCH_TABLES[1]] = table([
        entry({"meta.mssb_position": bit}, {}, f"Ingress.act_set_fractional_residual_bits_{bit}")
        for bit in range(width)
    ])
    pipeline[DDSKETCH_TABLES[2]] = table([
        entry({"meta.fractional_value": i},
              {"bucket_index_offset": row["offset"], "residual_value_threshold": row["threshold_set"][0]},
              "Ingress.act_set_bucket_index_offset")
        for i, row in enumerate(lookup)
    ])
    return ports, pipeline


def write_configs(output_dir, ports, pipeline):
    output_dir = Path(output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    configs = {"config.json": {**ports, **pipeline},
               "ports_config.json": ports, "tables_config.json": pipeline,
               "queues_config.json": {QUEUE_SCHED_TABLE: ports[QUEUE_SCHED_TABLE]},
               "ddsketch_config.json": {name: pipeline[name] for name in DDSKETCH_TABLES}}
    paths = []
    for filename, config in configs.items():
        path = output_dir / filename
        path.write_text(json.dumps(config, indent=2) + "\n")
        paths.append(path)
    return paths


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path, default=CONTROLLER_DIR / "configs",
                        help="Destination for the five JSON files (overwrites generated files)")
    parser.add_argument("--src-port", type=int, default=12)
    parser.add_argument("--dst-port", type=int, default=13,
                        help="Device port; P4 DST_PORT_FOR_SKETCH is currently 13")
    parser.add_argument("--speed", default="BF_SPEED_10G")
    parser.add_argument("--fec", default="BF_FEC_TYP_NONE")
    parser.add_argument("--port-operation", choices=("add", "mod"), default="add")
    parser.add_argument("--shaping-rate-kbps", type=int, default=1000000)
    parser.add_argument("--burst-bytes", type=int, default=16384)
    parser.add_argument("--tcp-src", default="16.0.0.0/8")
    parser.add_argument("--tcp-flags", nargs="+", type=lambda value: int(value, 0), default=[16, 24])
    parser.add_argument("--queue-map-from-switch", action="store_true",
                        help="Read the destination's actual TM queue mapping; otherwise assume default 8 queues/port")
    parser.add_argument("--grpc-addr", default="localhost:50052")
    parser.add_argument("--p4-name", default="pipesketch")
    parser.add_argument("--device-id", type=int, default=0)
    parser.add_argument("--client-id", type=int, default=2,
                        help="BFRT client ID for mapping lookup; use one not held by another controller")
    args = vars(parser.parse_args())
    output_dir = args.pop("output_dir")
    from_switch = args.pop("queue_map_from_switch")
    connection = {k: args.pop(k) for k in ("grpc_addr", "p4_name", "device_id", "client_id")}
    try:
        if from_switch:
            queue_priority_config(args["dst_port"])  # Validate device port before connecting.
            args["queue_mapping"] = read_queue_mapping(args["dst_port"], **connection)
        ports, pipeline = build_configs(**args)
    except ValueError as exc:
        parser.error(str(exc))
    for path in write_configs(output_dir, ports, pipeline):
        print(path)
    print("Generated all P4 tables, including 32 MSB, 32 fractional/residual, and 64 DDSketch offset entries.")
    print(f"Generated eight queue priorities for destination port {args['dst_port']} (logical queue 0 highest).")
    if not from_switch:
        print("Queue mapping assumes Tofino defaults; use --queue-map-from-switch if queues were remapped.")


if __name__ == "__main__":
    main()

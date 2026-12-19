#!/usr/bin/env python3
"""Interactive BFRT controller for ../p4_src/pipesketch.p4."""

import argparse
import cmd
import csv
import ipaddress
import json
import math
import os
import shlex
import sys
import time
import threading
from pathlib import Path

sde_install = Path(os.environ.get("SDE_INSTALL", "/opt/bf-sde-9.13.1/install"))
python_version = f"python{sys.version_info.major}.{sys.version_info.minor}"
sde_site_packages = sde_install / "lib" / python_version / "site-packages"
# BFRT must use the matching SDE protobuf/gRPC dependencies.
sys.path[:0] = [str(sde_site_packages), str(sde_site_packages / "tofino")]
import bfrt_grpc.client as client
from ddsketch import DDSketchTofinoTheor, BucketRangeExhausted
from pipesketch_manager import PipeSketchManager


def resolve(name, names):
    """Resolve full names or unambiguous dotted suffixes."""
    if name in names:
        return name
    matches = [n for n in names if n.endswith("." + name)]
    if len(matches) != 1:
        raise ValueError(f"Unknown or ambiguous name {name!r}; matches: {matches}")
    return matches[0]


def number(value):
    if isinstance(value, bool) or not isinstance(value, (int, str)):
        raise ValueError(f"Expected integer, got {value!r}")
    return int(value, 0) if isinstance(value, str) else value


def unique_object(pairs):
    result = {}
    for name, value in pairs:
        if name in result:
            raise ValueError(f"Duplicate JSON key: {name}")
        result[name] = value
    return result


def load_config(stream):
    return json.load(stream, object_pairs_hook=unique_object)


def unsigned(value, bits):
    if isinstance(value, str) and "." in value:
        value = int(ipaddress.IPv4Address(value))
    elif isinstance(value, str) and ":" in value:
        value = int(value.replace(":", ""), 16)
    value = number(value)
    if not 0 <= value < 2**bits:
        raise ValueError(f"{value} does not fit in {bits} unsigned bits")
    return value


class PipesketchController:
    def __init__(self, grpc_addr="localhost:50052", p4_name="pipesketch",
                 device_id=0, client_id=1):
        self.p4_name = p4_name
        self.device_id = device_id
        self.grpc_addr = grpc_addr
        self.client_id = client_id
        self.target_all = client.Target(device_id=device_id, pipe_id=0xffff)
        self._tables = {}
        self.bfrt_interface = client.ClientInterface(
            grpc_addr=grpc_addr, client_id=client_id, device_id=device_id)
        try:
            self.bfrt_interface.bind_pipeline_config(p4_name)
            self.bfrt_info = self.bfrt_interface.bfrt_info_get(p4_name)
            self.table_names = self.bfrt_info.table_name_list_get()
        except BaseException:
            self.teardown()
            raise

    def teardown(self):
        self.feedback_stop()
        if self.bfrt_interface is not None:
            self.bfrt_interface.tear_down_stream()
            self.bfrt_interface = None
            self._tables.clear()
            self._request_cache().clear()

    def target(self, pipe_id=0xffff):
        if pipe_id != 0xffff and not 0 <= pipe_id <= 3:
            raise ValueError("For Tofino 1, pipe must be 0..3 or all (0xffff)")
        return client.Target(device_id=self.device_id, pipe_id=pipe_id)

    def table(self, name):
        full_name = resolve(name, self.table_names)
        if full_name not in self._tables:
            self._tables[full_name] = self.bfrt_info.table_get(full_name)
        return self._tables[full_name]

    def describe(self, name):
        info = self.table(name).info
        return {
            "name": info.name_get(), "type": info.type_get(), "size": info.size_get(),
            "keys": {k: info.key_field_match_type_get(k) for k in info.key_field_name_list_get()},
            "data": {d: info.data_field_type_get(d) for d in info.data_field_name_list_get()},
            "actions": {a: info.data_field_name_list_get(a) for a in info.action_name_list_get()},
        }

    def _indexed_table(self, name, kind):
        table = self.table(name)
        if table.info.type_get() != kind:
            raise ValueError(f"{name} is not a {kind}")
        return table

    @staticmethod
    def _indices(table, index):
        size = table.info.size_get()
        indices = list(range(size)) if index == "all" else [number(index)]
        if any(i < 0 or i >= size for i in indices):
            raise ValueError(f"Index must be in 0..{size - 1}")
        return indices

    @staticmethod
    def _index_keys(table, indices, kind):
        field = "$REGISTER_INDEX" if kind == "Register" else "$COUNTER_INDEX"
        return [table.make_key([client.KeyTuple(field, i)]) for i in indices]

    def _indexed_write_plan(self, name, index, values, kind):
        table = self._indexed_table(name, kind)
        fields = table.info.data_field_name_list_get()
        if not isinstance(values, dict):
            if len(fields) != 1:
                raise ValueError(f"Specify all fields by name: {fields}")
            values = {fields[0]: values}
        resolved = {}
        for name, value in values.items():
            field = resolve(name, fields)
            if field in resolved:
                raise ValueError(f"Duplicate field {field}")
            value = number(value)
            bits = table.info.data_field_size_get(field)[1]
            if not 0 <= value < 2**bits:
                raise ValueError(f"{field} must fit in {bits} unsigned bits")
            resolved[field] = value
        # Structured register writes must not accidentally zero omitted members.
        if set(resolved) != set(fields):
            raise ValueError(f"Specify every data field: {fields}")
        data = table.make_data([client.DataTuple(k, val=v) for k, v in resolved.items()])
        keys = self._index_keys(table, self._indices(table, index), kind)
        return table, keys, [data] * len(keys)

    def write_values(self, name, index, values, kind="Register", pipe_id=0xffff):
        self._check_counter_scope(kind, pipe_id)
        if getattr(self, "_io_batch_size", 256) == 2048:
            return self._fast_write_values(self._indexed_table(name, kind), index, values, kind, pipe_id)
        self._empty_banks = set()  # Manual writes invalidate ownership-derived caches.
        self._published_bounds = None
        table, keys, data = self._indexed_write_plan(name, index, values, kind)
        target = self.target(pipe_id)
        batch_size = getattr(self, "_io_batch_size", 256)
        for start in range(0, len(keys), batch_size):
            table.entry_mod(target, keys[start:start + batch_size], data[start:start + batch_size])

    def read_values(self, name, index="all", kind="Register", pipe_id=0xffff):
        self._check_counter_scope(kind, pipe_id)
        table = self._indexed_table(name, kind)
        if getattr(self, "_io_batch_size", 256) == 2048:
            return self._fast_read_values(table, index, kind, pipe_id)
        keys = self._index_keys(table, self._indices(table, index), kind)
        target = self.target(pipe_id)
        result = []
        batch_size = getattr(self, "_io_batch_size", 256)
        if kind == "Counter":
            # Refresh the whole shadow once; from_hw=True on every entry issues
            # a separate blocking hardware synchronization for each bucket.
            table.operations_execute(target, "Sync")
        for start in range(0, len(keys), batch_size):
            for data, key in table.entry_get(target, keys[start:start + batch_size], {"from_hw": kind != "Counter"}):
                result.append({"key": key.to_dict(), "data": data.to_dict()})
        return result

    @staticmethod
    def _check_counter_scope(kind, pipe_id):
        if kind == "Counter" and pipe_id != 0xffff:
            raise ValueError("PipeSketch counters use all-pipe scope; use pipe_id=0xffff. Counts are summed across pipes.")

    def reset_values(self, name, index="all", kind="Register", pipe_id=0xffff):
        table = self._indexed_table(name, kind)
        self.write_values(name, index, {f: 0 for f in table.info.data_field_name_list_get()}, kind, pipe_id)

    def _request_cache(self):
        if not hasattr(self, "_fast_requests"):
            self._fast_requests = {}
        return self._fast_requests

    def _new_request(self, request_type, pipe_id):
        request = request_type()
        request.target.device_id = self.device_id
        request.target.pipe_id = pipe_id
        request.target.direction = 0xff
        request.target.prsr_id = 0xff
        return request

    @staticmethod
    def _check_response(response):
        errors = [s.message for s in response.status if s.canonical_code != 0]
        if errors:
            raise RuntimeError("BFRT request failed: " + "; ".join(errors))

    def _fast_read_values(self, table, index, kind, pipe_id):
        """Reuse a protobuf request and decode indexed integers directly.

        Restricted to the feedback loop's Register/Counter tables. Generic table
        configuration keeps the SDK's full validation and encoding path.
        """
        from bfrt_grpc import bfruntime_pb2 as pb
        cache = self._request_cache()
        cache_key = ("read", table.info.id_get(), pipe_id, index)
        spec = cache.get(cache_key)
        if spec is None:
            indices = self._indices(table, index)
            keys = self._index_keys(table, indices, kind)
            request = self._new_request(pb.ReadRequest, pipe_id)
            table._entry_read_req_make(request, keys, {"from_hw": kind != "Counter"}, None, False)
            names = {table.info.data_field_id_get(n): n for n in table.info.data_field_name_list_get()}
            register_fields = frozenset(n for n in names.values()
                if "$bfrt_field_class.register_data" in table.info.data_field_annotations_get(n))
            key_name = "$REGISTER_INDEX" if kind == "Register" else "$COUNTER_INDEX"
            spec = (request, names, register_fields, key_name, table.info.key_field_id_get(key_name), frozenset(indices))
            cache[cache_key] = spec
        request, names, register_fields, key_name, key_id, indices = spec
        if kind == "Counter":
            sync_key = ("sync", table.info.id_get(), pipe_id)
            sync = cache.get(sync_key)
            if sync is None:
                sync = self._new_request(pb.WriteRequest, pipe_id)
                update = sync.updates.add()
                update.type = pb.Update.INSERT
                update.entity.table_operation.table_id = table.info.id_get()
                update.entity.table_operation.table_operations_type = "Sync"
                cache[sync_key] = sync
            self._check_response(self.bfrt_interface.reader_writer_interface._write(sync))
        result, seen = [], set()
        for response in self.bfrt_interface.reader_writer_interface._read(request):
            self._check_response(response)
            for entity in response.entities:
                entry = entity.table_entry
                if entry.table_id != table.info.id_get() or len(entry.key.fields) != 1:
                    raise ValueError("Unexpected BFRT table or key in feedback response")
                key = entry.key.fields[0]
                if key.field_id != key_id or not key.HasField("exact"):
                    raise ValueError("Unexpected feedback index field")
                idx = int.from_bytes(key.exact.value, "big")
                if idx not in indices or idx in seen:
                    raise ValueError("Unexpected or duplicate feedback index")
                seen.add(idx)
                data = {}
                for field in entry.data.fields:
                    name = names[field.field_id]
                    if field.HasField("stream"):
                        value = int.from_bytes(field.stream, "big")
                    elif field.HasField("int_arr_val"):
                        value = list(field.int_arr_val.val)
                    else:
                        raise ValueError("Expected integer feedback data")
                    if name in register_fields:
                        # BFRT repeats each register field ID once per pipe.
                        # Match the SDK: preserve all values, even for one pipe.
                        values = data.setdefault(name, [])
                        if isinstance(value, list):
                            values.extend(value)
                        else:
                            values.append(value)
                    elif name in data:
                        raise ValueError(f"Duplicate feedback data field: {table.info.name_get()}.{name} at index {idx}")
                    else:
                        data[name] = value
                if len(data) != len(names):
                    raise ValueError("Incomplete feedback data fields")
                result.append({"key": {key_name: {"value": idx}}, "data": data})
        if seen != indices:
            raise ValueError("Incomplete feedback response; no state cleared")
        return result

    def _fast_write_values(self, table, index, values, kind, pipe_id):
        """Cache repeated selector writes and full-bank zero/reset requests."""
        from bfrt_grpc import bfruntime_pb2 as pb
        signature = tuple(sorted(values.items())) if isinstance(values, dict) else values
        key = ("write", table.info.id_get(), pipe_id, index, signature)
        cache = self._request_cache()
        request = cache.get(key)
        if request is None:
            table, keys, data = self._indexed_write_plan(table.info.name_get(), index, values, kind)
            request = self._new_request(pb.WriteRequest, pipe_id)
            request.atomicity = pb.WriteRequest.CONTINUE_ON_ERROR
            table._entry_write_req_make(request, keys, data, pb.Update.MODIFY)
            cache[key] = request
        self._check_response(self.bfrt_interface.reader_writer_interface._write(request))

    @staticmethod
    def _config_key(table, fields):
        info = table.info
        if not isinstance(fields, dict) or set(fields) != set(info.key_field_name_list_get()):
            raise ValueError(f"Required exact key field names: {info.key_field_name_list_get()}")
        tuples = []
        for name, spec in fields.items():
            kind = info.key_field_match_type_get(name).lower()
            spec = spec if isinstance(spec, dict) else {"value": spec}
            spec = dict(spec)
            if spec.pop("match_kind", kind).lower() != kind:
                raise ValueError(f"Wrong match_kind for {name}; expected {kind}")
            required = {"exact": {"value"}, "lpm": {"value", "prefix_len"},
                        "ternary": {"value", "mask"}, "range": {"low", "high"},
                        "optional": {"value", "is_valid"}}.get(kind)
            if required is None or set(spec) != required:
                raise ValueError(f"{name}: {kind} key requires {required}")
            if info.key_field_type_get(name) == "string":
                if kind != "exact" or not isinstance(spec["value"], str):
                    raise ValueError(f"{name} requires an exact string")
                tuples.append(client.KeyTuple(name, spec["value"]))
                continue
            bits = info.key_field_size_get(name)[1]
            if kind == "lpm":
                prefix = number(spec["prefix_len"])
                if not 0 <= prefix <= bits:
                    raise ValueError(f"{name}: prefix_len must be 0..{bits}")
                value = unsigned(spec["value"], bits)
                if value & ((1 << (bits - prefix)) - 1):
                    raise ValueError(f"{name}: LPM value must have zero host bits")
                tuples.append(client.KeyTuple(name, value, prefix_len=prefix))
            elif kind == "ternary":
                value, mask = unsigned(spec["value"], bits), unsigned(spec["mask"], bits)
                if value & ~mask:
                    raise ValueError(f"{name}: ternary value has bits outside its mask")
                tuples.append(client.KeyTuple(name, value, mask=mask))
            elif kind == "range":
                low, high = unsigned(spec["low"], bits), unsigned(spec["high"], bits)
                if low > high:
                    raise ValueError(f"{name}: low exceeds high")
                tuples.append(client.KeyTuple(name, low=low, high=high))
            elif kind == "optional":
                if not isinstance(spec["is_valid"], bool):
                    raise ValueError(f"{name}: is_valid must be boolean")
                tuples.append(client.KeyTuple(name, unsigned(spec["value"], bits), is_valid=spec["is_valid"]))
            else:
                value = unsigned(spec["value"], bits)
                if name in ("$REGISTER_INDEX", "$COUNTER_INDEX") and value >= info.size_get():
                    raise ValueError(f"{name} must be below {info.size_get()}")
                tuples.append(client.KeyTuple(name, value))
        return table.make_key(tuples)

    @staticmethod
    def _config_data(table, entry):
        info = table.info
        action = entry.get("action")
        actions = info.action_name_list_get()
        if action is not None and action not in actions:
            raise ValueError(f"Unknown action {action!r}; use full action names: {actions}")
        if actions and action is None:
            raise ValueError("An action is required")
        fields = entry.get("data", {})
        if not isinstance(fields, dict):
            raise ValueError("data must be an object")
        names = info.data_field_name_list_get(action)
        if set(fields) - set(names):
            raise ValueError(f"Unknown data fields {set(fields) - set(names)}; available: {names}")
        if info.type_get() == "Register" and set(fields) != set(names):
            raise ValueError(f"Register writes require every data field: {names}")
        # Action parameters are all supplied for this program's match-action tables.
        if action and set(fields) != set(names):
            raise ValueError(f"Action {action} requires data fields: {names}")
        tuples = []
        for name, value in fields.items():
            if info.data_field_read_only_get(name, action):
                raise ValueError(f"{name} is read-only")
            kind = info.data_field_type_get(name, action)
            repeated = info.data_field_repeated_get(name, action)
            if repeated:
                raise ValueError(f"Repeated data field {name} is not supported by this config loader")
            if kind == "string":
                if not isinstance(value, str):
                    raise ValueError(f"{name} requires a string")
                choices = info.data_field_allowed_choices_get(name, action)
                # SDE 9.13.1 sometimes returns 'string' instead of the enum choices.
                if isinstance(choices, (list, tuple)) and choices and value not in choices:
                    raise ValueError(f"{name} must be one of {choices}")
                tuples.append(client.DataTuple(name, str_val=value))
            elif kind == "bool":
                if not isinstance(value, bool):
                    raise ValueError(f"{name} requires a JSON boolean")
                tuples.append(client.DataTuple(name, bool_val=value))
            elif kind == "float":
                if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value):
                    raise ValueError(f"{name} requires a finite number")
                tuples.append(client.DataTuple(name, float_val=value))
            elif kind in ("bytes", "uint8", "uint16", "uint32", "uint64", "int8", "int16", "int32", "int64"):
                tuples.append(client.DataTuple(name, val=unsigned(value, info.data_field_size_get(name, action)[1])))
            else:
                raise ValueError(f"Unsupported data type {kind} for {name}")
        return table.make_data(tuples, action)

    def _check_sketch_schema(self):
        model = DDSketchTofinoTheor(32, 32, 1)
        for name in ("Ingress.cnt_bucket_set_1", "Ingress.cnt_bucket_set_2"):
            if self.table(name).info.size_get() != model.compute_bucket_number():
                raise ValueError("Load the included P4 build first: DDSketch needs 1026 buckets (separate zero bucket)")
        if self.table("Ingress.tbl_mssb_position").info.key_field_size_get("meta.data_value")[1] != 32:
            raise ValueError("Expected 32-bit DDSketch input")
        if self.table("Ingress.tbl_bucket_index_offset").info.key_field_size_get("meta.fractional_value")[1] != 6:
            raise ValueError("Expected six fractional bits")
        return model

    def sketch_init(self, pipe_id, window=1):
        """Initialize host-side sketch state; do not reset hardware."""
        if pipe_id == 0xffff:
            raise ValueError("Select a single pipe with 'pipe 0' (or 1..3) first")
        self.target(pipe_id)
        if any(getattr(self, attr, None) is not None for attr in ("_sketch_pending", "_depth_pending", "_feedback_pending")):
            raise ValueError("Finish the pending collection before reinitializing")
        model = self._check_sketch_schema()
        manager = PipeSketchManager(32, model.compute_bucket_number(), window)
        self.sketch_pipe = pipe_id
        self.sketch_manager = manager
        self._sketch_pending = None
        self._queue_depth_ewma = {}
        self._empty_banks = set()
        self._published_bounds = None
        return self.sketch_status()

    def _require_sketch(self):
        if getattr(self, "sketch_manager", None) is None:
            raise ValueError("Run sketch_init first")

    @staticmethod
    def _scalar(value):
        if isinstance(value, list):
            if len(value) != 1:
                raise ValueError("Expected exactly one pipe's value")
            value = value[0]
        if isinstance(value, bool) or not isinstance(value, int):
            raise ValueError("Expected an integer from BFRT")
        return value

    def _active_bucket_set(self):
        name = "Ingress.reg_bucket_set_control"
        rows = self.read_values(name, 0, pipe_id=0xffff)
        fields = self.table(name).info.data_field_name_list_get()
        if len(rows) != 1 or len(fields) != 1:
            raise ValueError("Expected one bucket selector entry")
        field = fields[0]
        if field not in rows[0]["data"]:
            raise ValueError(f"Missing bucket selector field: {field}")
        # SDK to_dict() also includes action_name and is_default_entry.
        # Only the schema's register field contains the per-pipe values.
        value = rows[0]["data"][field]
        values = value if isinstance(value, list) else [value]
        if not values or any(self._scalar(v) not in (0, 1) for v in values):
            raise ValueError("Invalid bucket selector values")
        if len(set(values)) != 1:
            raise ValueError("Bucket selectors differ across pipes; stop collection and inspect Ingress.reg_bucket_set_control before aligning them")
        return values[0]

    def sketch_read(self, set_id):
        """Read one set without modifying hardware or the host window."""
        self._require_sketch()
        if set_id not in (1, 2):
            raise ValueError("Set must be 1 or 2")
        rows = self.read_values(f"Ingress.cnt_bucket_set_{set_id}", "all", "Counter", 0xffff)
        counts = [None] * self.sketch_manager.bucket_num
        for row in rows:
            index = row["key"]["$COUNTER_INDEX"]["value"]
            if not 0 <= index < len(counts) or counts[index] is not None:
                raise ValueError("Invalid or duplicate counter index in BFRT response")
            counts[index] = self._scalar(row["data"]["$COUNTER_SPEC_PKTS"])
        if any(c is None or c < 0 for c in counts):
            raise ValueError("Incomplete or invalid counter snapshot; no counters cleared")
        return counts

    def sketch_clear(self, set_id):
        """Explicitly discard counts from an inactive set only."""
        self._require_sketch()
        if self._sketch_pending is not None:
            raise ValueError("Finish the pending sketch_collect first")
        if set_id not in (1, 2) or set_id == self._active_bucket_set() + 1:
            raise ValueError("Only an inactive set (1 or 2) may be cleared")
        self.reset_values(f"Ingress.cnt_bucket_set_{set_id}", "all", "Counter", 0xffff)

    def sketch_collect(self, drain_seconds=0.01):
        """Rotate sets, read the drained set, clear it, and retain an interval.

        Pending snapshots survive read/clear errors for retry within this process.
        A single controller must own the selector and these counters.
        """
        self._require_sketch()
        active = self._active_bucket_set()
        empty = self._empty_bank_cache()
        if self._sketch_pending is None:
            next_bank = (f"Ingress.cnt_bucket_set_{2 - active}", 0xffff)
            if next_bank not in empty and any(self.sketch_read(2 - active)):
                raise ValueError("Inactive set contains counts; inspect with sketch_read and explicitly sketch_clear it before collecting")
            self._sketch_pending = {"old": active, "new": 1 - active, "counts": None}
        pending = self._sketch_pending
        if active == pending["old"]:
            if pending["counts"] is not None:
                raise RuntimeError("Selector changed while a snapshot was pending; restore the new set before retrying")
            empty.discard((f"Ingress.cnt_bucket_set_{pending['new'] + 1}", 0xffff))
            self.write_values("Ingress.reg_bucket_set_control", 0, pending["new"], pipe_id=0xffff)
        if self._active_bucket_set() != pending["new"]:
            raise RuntimeError("Bucket selector did not switch; retry sketch_collect")
        if pending["counts"] is None:
            # Allow packets already in ingress to finish updating the old set.
            if drain_seconds:
                time.sleep(drain_seconds)
            pending["counts"] = self.sketch_read(pending["old"] + 1)
        self.reset_values(f"Ingress.cnt_bucket_set_{pending['old'] + 1}", "all", "Counter", 0xffff)
        empty.add((f"Ingress.cnt_bucket_set_{pending['old'] + 1}", 0xffff))
        self.sketch_manager.add_snapshot(pending["counts"])
        result = {"collected_set": pending["old"] + 1, "active_set": pending["new"] + 1,
                  "interval_count": sum(pending["counts"]),
                  "window_count": self.sketch_manager.value_count}
        self._sketch_pending = None
        return result

    def sketch_status(self):
        self._require_sketch()
        return {"pipe": self.sketch_pipe, "counter_scope": "all pipes", "buckets": self.sketch_manager.bucket_num,
                "window_intervals": self.sketch_manager.sliding_window_size,
                "intervals_collected": self.sketch_manager.intervals_collected,
                "window_count": self.sketch_manager.value_count,
                "pending_collection": self._sketch_pending is not None}

    @staticmethod
    def queue_quantiles(depth_sums, packet_counts, previous=None, depth_floor=1.0):
        """Smooth interval averages with alpha=0.125, then compute shares and cuts.

        None marks an uninitialized EWMA. Each round uses depth_sum/count when
        count is positive, otherwise 1. The first round seeds the EWMA directly.
        The floor affects weights, not the stored EWMA.
        """
        if not math.isfinite(depth_floor) or depth_floor <= 0:
            raise ValueError("depth_floor must be finite and positive")
        if len(depth_sums) != 8 or len(packet_counts) != 8:
            raise ValueError("Expected eight queue sums and packet counts")
        previous = [None] * 8 if previous is None else list(previous)
        if len(previous) != 8 or any(w is not None and (
                isinstance(w, bool) or not isinstance(w, (int, float)) or not math.isfinite(w) or w <= 0)
                for w in previous):
            raise ValueError("Previous EWMA depths must be positive and finite, or None for unobserved queues")
        averages = []
        for total, count, old in zip(depth_sums, packet_counts, previous):
            if any(isinstance(v, bool) or not isinstance(v, int) or v < 0 for v in (total, count)):
                raise ValueError("Queue statistics must be nonnegative integers")
            if (count == 0 and total != 0) or (count > 0 and total < count):
                raise ValueError("Invalid queue statistics (possible 32-bit wrap); expected depth_sum >= packet_count")
            
            # only update the EWMA average queue depth when a queue hast pacekt counts in the current update cycle
            # if count:
            #     observed = total / count
            #     smoothed = observed if old is None else old + 0.125 * (observed - old)
            
            # update the EWMA average queue dpeth with 1 if a queue does not have any packet count
            observed = total / count if count else 1.0
            smoothed = observed if old is None else old + 0.125 * (observed - old)
            
            
            averages.append(smoothed)
        # Scale by min(w) to avoid reciprocal underflow for very large w.
        effective = [max(depth_floor, w) for w in averages]
        scale = min(effective)
        weights = [scale / w for w in effective]
        normalizer = math.fsum(weights)
        shares = [v / normalizer for v in weights]
        quantiles = [min(1.0, math.fsum(shares[:j])) for j in range(1, 8)]
        return averages, shares, quantiles

    def _read_set_selector(self, name, pipe):
        rows = self.read_values(name, 0, pipe_id=pipe)
        field = self.table(name).info.data_field_name_list_get()[0]
        if len(rows) != 1:
            raise ValueError(f"Expected one selector entry for {name}")
        value = self._scalar(rows[0]["data"][field])
        if value not in (0, 1):
            raise ValueError(f"Invalid selector value for {name}: {value}")
        return value

    def queue_depth_read(self, set_id, pipe_id=0):
        """Read all eight structured queue-statistic registers on the egress pipe."""
        if set_id not in (1, 2):
            raise ValueError("Queue-depth set must be 1 or 2")
        table = self.table(f"Egress.reg_queue_depths_{set_id}")
        if table.info.size_get() != 8:
            raise ValueError("Expected eight queue-depth entries")
        names = table.info.data_field_name_list_get()
        sum_field = resolve("queue_depth_sum", names)
        count_field = resolve("queue_pkt_count", names)
        sums, counts = [None] * 8, [None] * 8
        for row in self.read_values(table.info.name_get(), "all", pipe_id=pipe_id):
            index = row["key"]["$REGISTER_INDEX"]["value"]
            if not 0 <= index < 8 or sums[index] is not None:
                raise ValueError("Invalid or duplicate queue-depth index")
            sums[index] = self._scalar(row["data"][sum_field])
            counts[index] = self._scalar(row["data"][count_field])
        if any(v is None for v in sums + counts):
            raise ValueError("Incomplete queue-depth snapshot; no registers cleared")
        return sums, counts

    def _empty_bank_cache(self):
        if not hasattr(self, "_empty_banks"):
            self._empty_banks = set()
        return self._empty_banks

    def queue_depth_collect(self, pipe_id=0, drain_seconds=0.001):
        """Rotate the egress statistics set and retain the drained snapshot on errors."""
        selector = "Egress.reg_queue_depth_set_control"
        active = self._read_set_selector(selector, pipe_id)
        pending = getattr(self, "_depth_pending", None)
        empty = self._empty_bank_cache()
        if pending is None:
            if (f"Egress.reg_queue_depths_{2 - active}", pipe_id) not in empty:
                sums, counts = self.queue_depth_read(2 - active, pipe_id)
                if any(sums + counts):
                    raise ValueError("Inactive queue-depth set is not empty; inspect it with reg read, then explicitly reset it if intended")
            pending = {"old": active, "new": 1 - active, "pipe": pipe_id, "snapshot": None}
            self._depth_pending = pending
        if pending["pipe"] != pipe_id:
            raise ValueError("Resume pending queue-depth collection on its original pipe")
        if active == pending["old"]:
            if pending["snapshot"] is not None:
                raise RuntimeError("Queue-depth selector changed during pending collection")
            empty.discard((f"Egress.reg_queue_depths_{pending['new'] + 1}", pipe_id))
            self.write_values(selector, 0, pending["new"], pipe_id=pipe_id)
        if self._read_set_selector(selector, pipe_id) != pending["new"]:
            raise RuntimeError("Queue-depth selector did not switch")
        if pending["snapshot"] is None:
            if drain_seconds:
                time.sleep(drain_seconds)
            pending["snapshot"] = self.queue_depth_read(pending["old"] + 1, pipe_id)
        self.reset_values(f"Egress.reg_queue_depths_{pending['old'] + 1}", "all", pipe_id=pipe_id)
        empty.add((f"Egress.reg_queue_depths_{pending['old'] + 1}", pipe_id))
        result = pending["snapshot"]
        self._depth_pending = None
        return result

    def _write_bound_batch(self, set_id, bounds):
        """Encode eight different register tables into one BFRT Write RPC.

        The SDE 9.13.1 table encoder is used here because the public table API
        batches entries only within a single table. The selector is NOT in this
        request: it is written separately only after every bound write succeeds.
        """
        from bfrt_grpc import bfruntime_pb2 as pb
        cache = self._request_cache()
        key = ("bounds", self.sketch_pipe, set_id)
        req = cache.get(key)
        if req is None:
            req = self._new_request(pb.WriteRequest, self.sketch_pipe)
            req.atomicity = pb.WriteRequest.CONTINUE_ON_ERROR
            for qid in range(8):
                table, keys, data = self._indexed_write_plan(f"Ingress.reg_bound_{qid}_{set_id}", 0, 0, "Register")
                table._entry_write_req_make(req, keys, data, pb.Update.MODIFY)
            cache[key] = req
        for update, value in zip(req.updates, bounds):
            update.entity.table_entry.data.fields[0].stream = value.to_bytes(4, "big")
        self._check_response(self.bfrt_interface.reader_writer_interface._write(req))

    def update_queue_bounds(self, bounds):
        self._require_sketch()
        if len(bounds) != 8 or bounds[0] != 0 or any(
                isinstance(b, bool) or not isinstance(b, int) or not 0 <= b < 2**32 for b in bounds):
            raise ValueError("Expected eight unsigned 32-bit bounds starting at zero")
        if any(a >= b for a, b in zip(bounds, bounds[1:])):
            raise ValueError("Queue bounds must be strictly increasing")
        selector = "Ingress.reg_queue_bound_set_control"
        active = self._read_set_selector(selector, self.sketch_pipe)
        new = 1 - active
        self._write_bound_batch(new + 1, bounds)
        # Never activate a partially written bank.
        self.write_values(selector, 0, new, pipe_id=self.sketch_pipe)
        if self._read_set_selector(selector, self.sketch_pipe) != new:
            raise RuntimeError("Queue-bound selector did not switch")
        return new + 1

    def feedback_step(self, egress_pipe=0, drain_seconds=0.001, depth_floor=1.0):
        """Collect depths and DDSketch, query cumulative quantiles, publish bounds."""
        self._require_sketch()
        self.target(egress_pipe)
        if not math.isfinite(drain_seconds) or drain_seconds < 0:
            raise ValueError("Drain delay must be finite and nonnegative")
        if not math.isfinite(depth_floor) or depth_floor <= 0:
            raise ValueError("Depth floor must be finite and positive")
        # Preserve completed stages if a later RPC fails and the user retries.
        pending = getattr(self, "_feedback_pending", None)
        if pending is None:
            pending = {"egress_pipe": egress_pipe, "depths": None, "sketch": None}
            self._feedback_pending = pending
        if pending["egress_pipe"] != egress_pipe:
            raise ValueError("Resume feedback on its original egress pipe")
        start = time.perf_counter()
        old_batch = getattr(self, "_io_batch_size", 256)
        self._io_batch_size = 2048  # one read/reset RPC for the 1026 bucket entries
        try:
            if pending["depths"] is None:
                pending["depths"] = self.queue_depth_collect(egress_pipe, drain_seconds)
            if pending["sketch"] is None:
                pending["sketch"] = self.sketch_collect(drain_seconds=drain_seconds)
            sums, counts = pending["depths"]
            previous = getattr(self, "_queue_depth_ewma", {}).get(egress_pipe)
            averages, shares, quantiles = self.queue_quantiles(
                sums, counts, previous, depth_floor)
            result = {"depth_sums": sums, "packet_counts": counts, "average_depths": averages,
                      "shares": shares, "quantiles": quantiles,
                      "window_count": pending["sketch"]["window_count"]}
            if not sum(counts):
                result.update(applied=False, reason="No queue-depth samples in this interval")
            elif not result["window_count"]:
                result.update(applied=False, reason="DDSketch summary is empty")
            else:
                try:
                    bounds = [0] + self.sketch_manager.get_quantile_values(quantiles, strictly_increasing=True)
                except BucketRangeExhausted as exc:
                    bounds = None
                    result.update(applied=False, reason=str(exc))
                if bounds is None:
                    pass  # Preserve current bounds; collect fresh samples next cycle.
                elif getattr(self, "_published_bounds", None) == (self.sketch_pipe, tuple(bounds)):
                    result.update(applied=False, reason="Bounds unchanged", bounds=bounds,
                                  active_bound_set=self._published_bound_set)
                else:
                    bank = self.update_queue_bounds(bounds)
                    self._published_bounds = (self.sketch_pipe, tuple(bounds))
                    self._published_bound_set = bank
                    result.update(applied=True, bounds=bounds, active_bound_set=bank)
            # Commit only when the round completes, so a failed write/retry
            # never feeds the same interval into the EWMA twice.
            if not hasattr(self, "_queue_depth_ewma"):
                self._queue_depth_ewma = {}

            
            


            # only update the EWMA average queue depth when a queue hast pacekt counts in the current update cycle
            # self._queue_depth_ewma[egress_pipe] = [
            #     average if count or (previous is not None and previous[q] is not None) else None
            #     for q, (average, count) in enumerate(zip(averages, counts))]
            
            # update the EWMA average queue dpeth with 1 if a queue does not have any packet count
            self._queue_depth_ewma[egress_pipe] = list(averages)
            
            
            self._feedback_pending = None
            result["cycle_ms"] = (time.perf_counter() - start) * 1000
            return result
        finally:
            self._io_batch_size = old_batch

    @staticmethod
    def _open_feedback_csv(path):
        """Open once with buffering; append only if the existing schema matches."""
        if path is None:
            return None, None
        path = Path(path).expanduser()
        header = (["timestamp_ns", "cycle", "ingress_pipe", "egress_pipe", "status", "reason",
                   "cycle_ms", "window_count", "active_bound_set"]
                  + [f"average_depth_{q}" for q in range(8)]
                  + [f"packet_count_{q}" for q in range(8)]
                  + [f"share_{q}" for q in range(8)]
                  + [f"bound_{q}" for q in range(8)])
        stream = path.open("a+", newline="", buffering=65536)
        try:
            stream.seek(0)
            existing = next(csv.reader(stream), None)
            if existing is not None and existing != header:
                raise ValueError("Existing feedback CSV header does not match; choose another file")
            stream.seek(0, 2)
            writer = csv.writer(stream)
            if existing is None:
                writer.writerow(header)
                stream.flush()
            return stream, writer
        except BaseException:
            stream.close()
            raise

    @staticmethod
    def _write_feedback_csv(writer, result, cycle, ingress_pipe, egress_pipe, error=False):
        if writer is None:
            return
        status = "error" if error else ("applied" if result.get("applied") else "skipped")
        writer.writerow([time.time_ns(), cycle, ingress_pipe, egress_pipe, status, result.get("reason", ""),
                         result.get("cycle_ms", ""), result.get("window_count", ""), result.get("active_bound_set", "")]
                        + result.get("average_depths", [""] * 8) + result.get("packet_counts", [""] * 8)
                        + result.get("shares", [""] * 8)
                        + result.get("bounds", [""] * 8))

    def feedback_once(self, csv_path=None, **options):
        """Run and optionally log one update; the background loop keeps its file open."""
        stream, writer = self._open_feedback_csv(csv_path)
        try:
            result = self.feedback_step(**options)
            self._write_feedback_csv(writer, result, 1, self.sketch_pipe, options.get("egress_pipe", 0))
            return result
        finally:
            if stream is not None:
                stream.close()

    def feedback_running(self):
        thread = getattr(self, "_feedback_thread", None)
        return thread is not None and thread.is_alive()

    def feedback_status(self):
        stats = dict(getattr(self, "_feedback_stats", {}))
        stats["running"] = self.feedback_running()
        return stats

    def feedback_start(self, interval_seconds=0.0, egress_pipe=0, drain_seconds=0.001, depth_floor=1.0,
                       csv_path=None, csv_flush_every=100):
        self._require_sketch()
        if self.feedback_running():
            raise ValueError("Feedback loop is already running")
        for name, value in (("interval", interval_seconds), ("drain", drain_seconds), ("floor", depth_floor)):
            if not math.isfinite(value) or value < 0 or (name == "floor" and value == 0):
                raise ValueError(f"Invalid {name} value")
        if type(csv_flush_every) is not int or csv_flush_every < 1:
            raise ValueError("csv_flush_every must be a positive integer")
        self.target(egress_pipe)
        stream, writer = self._open_feedback_csv(csv_path)
        self._feedback_stop_event = threading.Event()
        self._feedback_stats = {"cycles": 0, "updates": 0, "error": None, "csv_rows": 0,
                                "csv_path": str(csv_path) if csv_path is not None else None,
                                "interval_ms": interval_seconds * 1000, "drain_ms": drain_seconds * 1000,
                                "ingress_pipe": self.sketch_pipe, "egress_pipe": egress_pipe}

        def run():
            started = time.perf_counter()
            try:
                while not self._feedback_stop_event.is_set():
                    cycle_start = time.perf_counter()
                    try:
                        result = self.feedback_step(egress_pipe, drain_seconds, depth_floor)
                    except Exception as exc:
                        self._feedback_stats = {**self._feedback_stats, "error": str(exc)}
                        self._write_feedback_csv(writer, {"reason": str(exc),
                            "cycle_ms": (time.perf_counter() - cycle_start) * 1000},
                            self._feedback_stats["cycles"] + 1, self.sketch_pipe, egress_pipe, error=True)
                        if writer is not None:
                            self._feedback_stats["csv_rows"] += 1
                        break
                    stats = self._feedback_stats
                    cycles = stats["cycles"] + 1
                    self._feedback_stats = {**stats, "cycles": cycles,
                                            "updates": stats["updates"] + int(result["applied"]), "last": result,
                                            "average_cycle_ms": (time.perf_counter() - started) * 1000 / cycles}
                    self._write_feedback_csv(writer, result, cycles, self.sketch_pipe, egress_pipe)
                    if stream is not None:
                        self._feedback_stats["csv_rows"] += 1
                        if cycles % csv_flush_every == 0:
                            stream.flush()
                    remaining = interval_seconds - (time.perf_counter() - cycle_start)
                    if remaining > 0:
                        self._feedback_stop_event.wait(remaining)
            except Exception as exc:
                self._feedback_stats = {**self._feedback_stats, "error": f"CSV logging failed: {exc}; prior error: {self._feedback_stats.get('error')}"}
            finally:
                if stream is not None:
                    try:
                        stream.close()  # Flush buffered rows on stop/error/exit.
                    except Exception as exc:
                        self._feedback_stats = {**self._feedback_stats, "error": f"CSV close failed: {exc}"}
        self._feedback_thread = threading.Thread(target=run, name="pipesketch-feedback", daemon=True)
        try:
            self._feedback_thread.start()
        except BaseException:
            if stream is not None:
                stream.close()
            self._feedback_thread = None
            raise
        return self.feedback_status()

    def feedback_stop(self):
        thread = getattr(self, "_feedback_thread", None)
        if thread is not None:
            self._feedback_stop_event.set()
            thread.join(timeout=2.0)
            if thread.is_alive():
                raise RuntimeError("Stop requested; waiting for the in-flight BFRT cycle. Retry feedback_stop before disconnecting")
        return self.feedback_status()

    def plan_tables(self, config):
        """Encode every enabled entry before the first hardware write."""
        if not isinstance(config, dict):
            raise ValueError("Config must be an object keyed by full BFRT table names")
        plans = []
        for name, spec in config.items():
            try:
                if not isinstance(spec, dict):
                    raise ValueError("Table configuration must be an object")
                allowed = {"operation", "pipe_id", "order", "enabled", "description", "entries", "default_entry"}
                if set(spec) - allowed:
                    raise ValueError(f"Unknown table options: {set(spec) - allowed}")
                if not isinstance(spec.get("enabled", True), bool):
                    raise ValueError("enabled must be boolean")
                if not spec.get("enabled", True):
                    continue
                if name not in self.table_names:
                    raise ValueError("Use the exact table name shown by tables")
                table = self.table(name)
                operation = spec["operation"]
                if operation not in ("add", "mod", "upsert"):
                    raise ValueError("operation must be add, mod, or upsert")
                pipe = spec.get("pipe_id", "all")
                target = self.target(0xffff if pipe == "all" else number(pipe))
                keys, data = [], []
                entries = spec["entries"]
                if not isinstance(entries, list):
                    raise ValueError("entries must be an array")
                for entry in entries:
                    if not isinstance(entry, dict) or set(entry) - {"keys", "action", "data"}:
                        raise ValueError("Entry needs keys, optional action, and data")
                    key = self._config_key(table, entry["keys"])
                    if key in keys:
                        raise ValueError(f"Duplicate key: {key.to_dict()}")
                    keys.append(key)
                    data.append(self._config_data(table, entry))
                if len(keys) > table.info.size_get():
                    raise ValueError("Entry count exceeds table capacity")
                default = spec.get("default_entry")
                if default is not None:
                    if not isinstance(default, dict) or set(default) - {"action", "data"}:
                        raise ValueError("default_entry accepts action and data only")
                    default = self._config_data(table, default)
                plans.append({"table": table, "target": target, "operation": operation,
                              "keys": keys, "data": data, "default": default,
                              "order": number(spec.get("order", 0))})
            except Exception as exc:
                raise ValueError(f"{name}: {exc}") from exc
        return sorted(plans, key=lambda plan: plan["order"])

    def init_tables(self, config, dry_run=False):
        # Reject an older build where the zero bucket collides with positives.
        if any(name.endswith(("tbl_mssb_position", "tbl_set_fractional_residual_bits_step_1", "tbl_bucket_index_offset"))
               and spec.get("enabled", True) for name, spec in config.items()):
            self._check_sketch_schema()
        plans = self.plan_tables(config)
        if not dry_run:
            self._empty_banks = set()
            self._published_bounds = None
        summary = []
        for plan in plans:
            table = plan["table"]
            name = table.info.name_get()
            summary.append({"table": name, "operation": plan["operation"],
                            "entries": len(plan["keys"]), "order": plan["order"],
                            "pipe_id": plan["target"].pipe_id_, "default_entry": plan["default"] is not None})
            if dry_run:
                continue
            try:
                method = getattr(table, {"add": "entry_add", "mod": "entry_mod", "upsert": "entry_add_or_mod"}[plan["operation"]])
                for start in range(0, len(plan["keys"]), 256):
                    response = method(plan["target"], plan["keys"][start:start+256], plan["data"][start:start+256])
                    if response is not None:
                        list(response)
                if plan["default"] is not None:
                    table.default_entry_set(plan["target"], plan["default"])
            except Exception as exc:
                raise RuntimeError(f"{name}: write failed; earlier writes may have succeeded: {exc}") from exc
        return {"dry_run": dry_run, "tables": summary,
                "disabled": [n for n, s in config.items() if not s.get("enabled", True)]}

class ControllerShell(cmd.Cmd):
    intro = "PipeSketch controller. Type help for commands; init connects to BFRT."
    prompt = "controller> "

    def __init__(self, grpc_addr="localhost:50052", p4_name="pipesketch", device_id=0, client_id=1):
        super().__init__()
        self.connection_args = (grpc_addr, p4_name, device_id, client_id)
        self.controller = None
        self.pipe_id = 0xffff

    def emptyline(self):
        pass

    def onecmd(self, line):
        try:
            command = line.strip().split(maxsplit=1)[0] if line.strip() else ""
            if self.controller is not None and self.controller.feedback_running() and command not in (
                    "", "help", "status", "feedback_status", "feedback_stop", "teardown", "exit", "EOF"):
                raise ValueError("Stop feedback before running other controller commands")
            return super().onecmd(line)
        except Exception as exc:
            print(f"Error: {exc}")
            return False

    def connected(self):
        if self.controller is None:
            raise ValueError("Run init first")
        return self.controller

    @staticmethod
    def show(value):
        print(json.dumps(value, indent=2))

    def do_init(self, arg):
        """init: Connect once and cache BFRT metadata. Does not program hardware."""
        if arg.strip():
            raise ValueError("Usage: init")
        if self.controller is not None:
            print("Already connected; teardown before reconnecting.")
            return
        start = time.perf_counter()
        self.controller = PipesketchController(*self.connection_args)
        print(f"Connected to {self.connection_args[0]} ({self.connection_args[1]}) in {time.perf_counter() - start:.3f}s.")

    def do_teardown(self, arg):
        """teardown: Close BFRT connection; tables and registers remain programmed."""
        if self.controller is not None:
            self.controller.teardown()
            self.controller = None
        print("Disconnected.")

    def do_status(self, arg):
        """status: Show local connection state (does not probe server health)."""
        self.show({"initialized": self.controller is not None,
                   "grpc_addr": self.connection_args[0], "p4_name": self.connection_args[1],
                   "client_id": self.connection_args[3], "pipe": self.pipe_id})

    def do_pipe(self, arg):
        """pipe all|0|1|2|3: Set register/table pipe and subsequent sketch_init bound pipe; counters always use all pipes."""
        pipe_id = 0xffff if arg.strip() == "all" else number(arg.strip())
        self.connected().target(pipe_id)
        self.pipe_id = pipe_id
        print(f"Selected pipe: {arg.strip()}")

    def do_tables(self, arg):
        """tables [substring]: List loaded table/register/counter names and types."""
        controller = self.connected()
        for name in sorted(controller.table_names):
            if arg.strip() in name:
                print(f"{name}  {controller.table(name).info.type_get()}")

    def do_info(self, arg):
        """info TABLE: Show exact key/data/action names from the loaded program."""
        self.show(self.connected().describe(arg.strip()))

    def do_dump(self, arg):
        """dump TABLE: Read table entries from hardware on the selected pipe."""
        controller = self.connected()
        if controller.table(arg.strip()).info.type_get() == "Counter":
            print("Counter scope: all pipes (summed).")
            self.show(controller.read_values(arg.strip(), "all", "Counter"))
            return
        for data, key in controller.table(arg.strip()).entry_get(controller.target(self.pipe_id), flags={"from_hw": True}):
            self.show({"key": key.to_dict() if key else None, "data": data.to_dict()})

    def do_init_tables(self, arg):
        """init_tables CONFIG.json [--dry-run]: Apply table-name-keyed entries using each table's operation and pipe_id."""
        args = shlex.split(arg)
        if len(args) not in (1, 2) or (len(args) == 2 and args[1] != "--dry-run"):
            raise ValueError("Usage: init_tables CONFIG.json [--dry-run]")
        with open(Path(args[0]).expanduser()) as stream:
            config = load_config(stream)
        self.show(self.connected().init_tables(config, dry_run=len(args) == 2))

    @staticmethod
    def _values(tokens):
        if len(tokens) == 1 and "=" not in tokens[0]:
            return number(tokens[0])
        result = {}
        for token in tokens:
            name, value = token.split("=", 1)
            if name in result:
                raise ValueError(f"Duplicate field {name}")
            result[name] = number(value)
        return result

    def _state_command(self, arg, kind):
        args = shlex.split(arg)
        if len(args) < 3:
            raise ValueError("Usage: reg|counter read|write|reset NAME INDEX|all [VALUE or FIELD=VALUE ...]")
        op, name, index, *values = args
        controller = self.connected()
        target_pipe = 0xffff if kind == "Counter" else self.pipe_id
        if kind == "Counter":
            print("Counter scope: all pipes (summed reads; writes/resets affect every pipe).")
        if op == "read" and not values:
            self.show(controller.read_values(name, index, kind, target_pipe))
        elif op == "write" and values:
            controller.write_values(name, index, self._values(values), kind, target_pipe)
            print("Write complete.")
        elif op == "reset" and not values:
            controller.reset_values(name, index, kind, target_pipe)
            print("Reset complete.")
        else:
            raise ValueError("Use read/reset with no value, or write with a value")

    def do_reg(self, arg):
        """reg read|write|reset NAME INDEX|all [VALUE or FIELD=VALUE ...]: Register access."""
        self._state_command(arg, "Register")

    def do_counter(self, arg):
        """counter read|write|reset NAME INDEX|all [VALUE or FIELD=VALUE ...]: All-pipe counter access; reads sum across pipes."""
        self._state_command(arg, "Counter")

    def do_sketch_init(self, arg):
        """sketch_init [WINDOW]: Prepare global sketch and pin the selected pipe for bound writes; no hardware writes."""
        self.show(self.connected().sketch_init(self.pipe_id, number(arg.strip()) if arg.strip() else 1))

    def do_sketch_status(self, arg):
        """sketch_status: Show pinned pipe, window counts and pending collection state."""
        self.show(self.connected().sketch_status())

    def do_sketch_read(self, arg):
        """sketch_read SET: Read set 1 or 2 without changes; print nonzero buckets."""
        counts = self.connected().sketch_read(number(arg.strip()))
        self.show({"total": sum(counts), "nonzero_buckets": {i: c for i, c in enumerate(counts) if c}})

    def do_sketch_clear(self, arg):
        """sketch_clear SET: Explicitly clear an inactive set (1 or 2)."""
        self.connected().sketch_clear(number(arg.strip()))
        print("Inactive bucket set cleared.")

    @staticmethod
    def _feedback_options(arg):
        options = {"interval_seconds": 0.0, "egress_pipe": 0, "drain_seconds": 0.001, "depth_floor": 1.0, "csv_path": None, "csv_flush_every": 100}
        names = {"--interval-ms": ("interval_seconds", float, 0.001),
                 "--drain-ms": ("drain_seconds", float, 0.001),
                 "--egress-pipe": ("egress_pipe", int, 1),
                 "--depth-floor": ("depth_floor", float, 1),
                 "--csv": ("csv_path", str, 1),
                 "--csv-flush-every": ("csv_flush_every", int, 1)}
        tokens = shlex.split(arg)
        if len(tokens) % 2:
            raise ValueError("Options need values: --interval-ms N --drain-ms N --egress-pipe N --depth-floor N")
        seen = set()
        for flag, value in zip(tokens[::2], tokens[1::2]):
            if flag not in names or flag in seen:
                raise ValueError(f"Unknown or repeated option: {flag}")
            seen.add(flag)
            key, convert, factor = names[flag]
            options[key] = convert(value) * factor
        return options

    def do_feedback_once(self, arg):
        """feedback_once [--csv PATH --egress-pipe 0 --drain-ms 1 --depth-floor 1]: Collect and update bounds once."""
        options = self._feedback_options(arg)
        options.pop("interval_seconds")
        options.pop("csv_flush_every")
        self.show(self.connected().feedback_once(**options))

    def do_feedback_start(self, arg):
        """feedback_start [--csv PATH --csv-flush-every 100 --interval-ms 0 --drain-ms 1 --egress-pipe 0 --depth-floor 1]: Start background adaptation; interval 0 runs back-to-back."""
        self.show(self.connected().feedback_start(**self._feedback_options(arg)))

    def do_feedback_status(self, arg):
        """feedback_status: Show cycle timing, depth averages, shares, bounds, and errors."""
        self.show(self.connected().feedback_status())

    def do_feedback_stop(self, arg):
        """feedback_stop: Finish the in-flight cycle and stop adaptation."""
        self.show(self.connected().feedback_stop())

    def do_exit(self, arg):
        """exit: Disconnect and close the shell."""
        self.do_teardown("")
        return True

    def do_EOF(self, arg):
        print()
        return self.do_exit(arg)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--grpc-addr", default="localhost:50052")
    parser.add_argument("--p4-name", default="pipesketch")
    parser.add_argument("--device-id", type=int, default=0)
    parser.add_argument("--client-id", type=int, default=1, help="Unique BFRT client ID (default: 1)")
    args = parser.parse_args()
    shell = ControllerShell(args.grpc_addr, args.p4_name, args.device_id, args.client_id)
    try:
        shell.cmdloop()
    except KeyboardInterrupt:
        print()
    finally:
        if shell.controller is not None:
            shell.do_teardown("")


if __name__ == "__main__":
    main()

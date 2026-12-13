"""Read the PC 1.1 GstKeyBinding section without touching the game's files."""
import argparse
import hashlib
import json
import struct
import sys
from pathlib import Path


# Observations for the tested PC 1.1 executable. A different layout can be valid.
# Hash IDs, slot types and flags in serialization order. Exclude user key codes.
LAYOUTS = {
    "4ca59d56e8b057c1dc5fa61fe7f49891fa25512173df6087254cc59acdee0c7a": "Vehicle Inputs",
    "4d8f49de841ab12be3033e27a0f2b8b6bbbec085a8168e13759a40a1232b02db": "infantry",
}


class Reader:
    def __init__(self, data):
        self.data = data
        self.pos = 0

    def take(self, size):
        end = self.pos + size
        if end > len(self.data):
            raise ValueError(f"truncated at 0x{self.pos:x}, need {size} bytes")
        self.pos = end
        return self.data[end - size:end]

    def u32(self):
        return struct.unpack("<I", self.take(4))[0]


def vehicle_block(body):
    reader = Reader(body)
    reader.take(4)
    found = None
    for group in range(9):
        for _ in range(reader.u32()):
            kind = reader.u32()
            name = reader.take(reader.u32())
            if not name.endswith(b"\0"):
                raise ValueError(f"invalid option name in group {group}")
            size = reader.u32()
            offset = reader.pos
            block = reader.take(size)
            if group == 8 and name == b"Vehicle Inputs\0":
                if kind != 5 or found is not None:
                    raise ValueError("unexpected type or duplicate Vehicle Inputs option")
                found = offset, block
    if found is None:
        raise ValueError("GstKeyBinding / Vehicle Inputs absent")
    return found


def parse(body):
    offset, block = vehicle_block(body)
    r = Reader(block)
    if r.u32() != 0xABCDEF01:
        raise ValueError("unrecognized Vehicle Inputs marker")
    actions = []
    layout = hashlib.sha256()
    kinds = ("keyboard", "mouse", "pad", "wheel")
    total = 0
    for _ in range(r.u32()):
        action = r.u32()
        bindings = []
        count = r.u32()
        layout.update(struct.pack("<II", action, count))
        for _ in range(count):
            kind, flag, code, aux = struct.unpack("<4I", r.take(16))
            if kind >= len(kinds):
                raise ValueError(f"action {action}: invalid binding type {kind}")
            layout.update(struct.pack("<II", kind, flag))
            bindings.append(dict(device=kinds[kind], flag=flag, code=code, aux=aux))
            total += 1
        actions.append(dict(id=action, bindings=bindings))
    if r.pos != len(block):
        raise ValueError(f"unexpected trailing data: {len(block) - r.pos} bytes")
    return dict(offset=offset, size=len(block), sha256=hashlib.sha256(block).hexdigest(),
                observed_layout=LAYOUTS.get(layout.hexdigest(), "unknown"),
                layout_sha256=layout.hexdigest(),
                action_count=len(actions), binding_count=total, actions=actions)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("body", type=Path, help="PROF_SAVE_body or its backup")
    ap.add_argument("--compare", type=Path, help="another PROF_SAVE_body")
    ap.add_argument("--details", action="store_true", help="include every decoded record")
    args = ap.parse_args()
    try:
        report = parse(args.body.read_bytes())
        if args.compare:
            other = parse(args.compare.read_bytes())
            report["same_block"] = report["sha256"] == other["sha256"]
            report["other_sha256"] = other["sha256"]
            report["other_observed_layout"] = other["observed_layout"]
            left, right = report["actions"], other["actions"]
            keys = {x["id"] for x in left + right}
            report["changed_action_ids"] = sorted(
                k for k in keys if [x for x in left if x["id"] == k] !=
                [x for x in right if x["id"] == k])
        if not args.details:
            del report["actions"]
        print(json.dumps(report, indent=2))
    except (ValueError, OSError) as exc:
        print(f"Cannot inspect profile: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

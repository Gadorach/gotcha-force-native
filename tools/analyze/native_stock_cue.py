"""Compare authored entry-stock admission and later cue debit against live stock evidence."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_live_b_stock as original

s, d = original.s, original.d
SOURCE = "gg4e08-live-b-stock.json"
PRIOR = "fb4ba1713a53d29cb23d8c762faa26e359a60be7edd0555198ef8331c0b8876c"
PROFILES = {
    "0801": "d485b1f3ca6fee93178c2bdfd0916689e38ff3c0d1f37b5c320666c0221956d1",
    "0802": "57a854f66326d0f0fa39d6b4b1efcf7e838e3266a12fa200f40b68dad0ad2770",
}
LABELS = ("tao-authored", "gold-authored-entry", "gold-matched-operands-entry", "gold-cue-after-refill",
          "gold-no-press", "gold-cue-before-refill", "gold-cue-on-refill")
FIELDS = ("first_paid_visit", "last_early_paid_visit", "first_refill_visit", "cap_refill_visit", "clock_after_second_debit",
          "trial_press", "action_start", "entry_refused", "trial_marker", "trial_paid", "cue_debit_refused",
          "total_paid", "ending_stock")
EXPECTED = (
    (24, 64, 205, 384, 320, 0, 0, 0, 0, 0, 0, 2, 5),
    (20, 540, 720, 720, 0, 718, 0, 718, 0, 0, 0, 10, 10),
    (21, 541, 841, 841, 0, 839, 0, 839, 0, 0, 0, 10, 10),
    (21, 541, 841, 841, 0, 839, 839, 0, 848, 848, 0, 11, 9),
    (21, 541, 841, 841, 0, 0, 0, 0, 0, 0, 0, 10, 10),
    (21, 541, 841, 841, 0, 829, 829, 0, 838, 0, 838, 10, 10),
    (21, 541, 841, 841, 0, 832, 832, 0, 841, 841, 0, 11, 9),
)


def payload(root):
    packet = []
    for model, digest in PROFILES.items():
        parent = root/f"gg4e08-{model}"
        if parent.is_symlink():
            raise ValueError("stock cue playback needs regular installed package directories")
        manifest = s.read_bounded(parent/"borg.manifest", 4096).decode("ascii").splitlines()
        index = json.loads(s.read_bounded(parent/"source-index.json", 256 << 10))
        rows = s.read_bounded(parent/"gameplay.txt", 16 << 10)
        identity = "gg4e08:"+model
        if (not {"id="+identity, "gameplay=gameplay.txt"}.issubset(manifest)
                or (index["id"], index["variant"], index["asset_sha256"]["gameplay.txt"], sha256(rows).hexdigest())
                != (identity, 0, digest, digest)):
            raise ValueError("stock cue playback requires the unchanged normal authored gameplay rows")
        packet.append(struct.pack(">I", len(rows))+rows)
    return b"".join(packet)


def decode(text, prior):
    trace = d.Report(text, len(LABELS))
    cases = []
    for index, (name, expected) in enumerate(zip(LABELS, EXPECTED, strict=True)):
        actual = trace.take("native-stock-cue", (index,), "d"*len(FIELDS))
        if actual!=expected:
            raise ValueError(f"authored stock or cue boundaries changed: {name}")
        values = dict(zip(FIELDS, actual, strict=True))
        cases.append({"case": name, **values})
    gold = next(r for r in prior["cases"] if r["borg"]=="gg4e08:0802" and not r["press_before_refill_suppressed"])
    source_refill, = gold["stock_restored_visits"]
    source_pay = gold["paid_factory_visits"][-1]
    aligned = cases[3]
    if (gold["empty_check_visits"][-1]-source_refill, source_pay-source_refill)!=(
            aligned["trial_press"]-aligned["cap_refill_visit"], aligned["trial_paid"]-aligned["cap_refill_visit"]):
        raise ValueError("authored cue-only trial lost its relative source comparison")
    return cases


def export(root, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("native stock cue output already exists")
    prior = s.read_metadata(s.MAPS/SOURCE, PRIOR)
    result = run([native.resolve(strict=True), "--installed"], input=payload(root), capture_output=True, timeout=25)
    if result.returncode or result.stderr:
        raise ValueError("installed stock cue fixture failed: "+result.stderr.decode("utf-8", "replace").strip())
    cases = decode(result.stdout.decode("ascii"), prior)
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-native-stock-cue", "revision": 1, "live_b_stock_sha256": PRIOR,
            "installed_gameplay_sha256": {"gg4e08:"+key: value for key, value in PROFILES.items()},
            "native_report_sha256": sha256(result.stdout).hexdigest(),
            "matched_clock_and_marker_operands": {"refill": 300, "release_frame": 9},
            "refusal_boundary": "native-missing-socket-not-source-carrier-pool",
            "cases": cases,
        }, expanded=("cases",)))
    print("Native stock cue: early entry refusal, paid later cue, before/on-refill and omitted-press controls")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("root", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))

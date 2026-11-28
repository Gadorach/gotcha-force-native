"""Compare the native scheduler's carrier motion against loaded Bomber evidence."""
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path
from subprocess import run

from tools.analyze import retail_bomber_flight as flight


RECEIPT = "d366554b680d22c73f6f820ddb2bf8cd049f69a01f47d0284a998043e0b1df3b"


def expected(witness):
    launch = witness["samples"][0]
    position = flight.values(launch["position_bits"])
    direction = flight.values(witness["direction_bits"])
    speed, anchor, threshold, angle = 5., 0., 0., 0
    life = witness["initial_countdown"]
    for n in range(1, flight.VISITS + 1):
        if 1 < n < flight.STOP:
            position, speed = flight.remote.flight_step(position, direction, speed)
        elif n == flight.STOP:
            speed = 0.
            anchor, threshold = flight.start_bob(position[1], 0., angle)
        elif n > flight.STOP:
            y, anchor, angle = flight.bob_step(anchor, threshold, angle)
            position = (position[0], y, position[2])
        yield [str(n), str(life-n+1), str(int(n >= flight.STOP)), f"{angle:04X}",
               *map(flight.bits, (speed, *position, anchor, threshold))]


def original_rows(root, witness):
    model = int(witness["borg"][-4:], 16)
    name = flight.placement.SCOPE[model][0]
    raw = flight.s.read_bounded(root / f"{name}.report", 48_000)
    if sha256(raw).hexdigest() != witness["observation_sha256"]:
        raise ValueError("unqualified original Bomber report")
    rows = (line.split() for line in raw.decode("ascii").splitlines() if line.startswith("bomber-flight-visit:"))
    return [[*row[2:10], row[14], row[16]] for row in rows]


def smoke(binary, original):
    receipt = flight.s.read_metadata(flight.s.MAPS / "gg4e08-bomber-flight.json", RECEIPT)
    for witness in receipt["witnesses"]:
        sample = witness["samples"][0]
        supplied = (str(witness["initial_countdown"]), *sample["position_bits"], *witness["direction_bits"])
        passed = run([str(binary), "--motion-report"], input=" ".join(supplied), capture_output=True, text=True, timeout=20)
        assert passed.returncode == 0 and not passed.stderr, passed.stderr
        rows = [line.split() for line in passed.stdout.splitlines()]
        assert len(rows) == flight.VISITS and all(r[0] == "native-placement-motion:" and len(r) == 11 for r in rows), rows
        rows = [r[1:] for r in rows]
        for sample in witness["samples"]:
            n = sample["visit_from_b"]
            assert rows[n-1] == [str(n), str(sample["countdown"]), str(sample["substate"]), sample["angle"],
                                 sample["speed_bits"], *sample["position_bits"], sample["anchor_bits"][1],
                                 sample["minimum_anchor_y_bits"]], (witness["borg"], n, rows[n-1])
        assert rows == list(expected(witness)), witness["borg"]
        if original is not None:
            assert rows == original_rows(original, witness), witness["borg"]
    suffix = " and the original fixture" if original is not None else ""
    print(f"320 native carrier visits match the reference{suffix}, including all 34 receipt samples PASS")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--original-reports", type=Path)
    opts = parser.parse_args()
    smoke(opts.binary.resolve(strict=True), opts.original_reports)

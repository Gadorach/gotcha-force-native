"""Exercise an authored placement through the shared desktop Battle Test."""
from argparse import ArgumentParser
from pathlib import Path
import re
from subprocess import run
from tempfile import TemporaryDirectory

from tools.extract.demo_borgs import prepare
from tools.extract.portable_stage_example import prepare_stage


def smoke(binary):
    binary = binary.resolve(strict=True)
    with TemporaryDirectory(prefix="gf-placement-") as tmp:
        root = Path(tmp) / "content"
        prepare(root)
        prepare_stage(root)
        path = root / "borgs/flight-stick/gameplay.txt"
        rules = (
            "GFBORG-GAMEPLAY 1\nvariant=normal\nhealth=160\nmovement=grounded-v1|5|13|15\n"
            "rig-prefix=body.prefix\npose-profile=body.pose\nidle=0:0\nwalk=0:1\nair=0:2\ndash=0:3\n"
            "stock=paint|2|on-return\nprojectile=parent|orb|1|5|0|0|0|18|8|9|ignore-floor\n"
            "look=parent|18|238|155|82\nprojectile-placement=parent|dual-role-v1|7\n"
            "move=place|b|10|grounded|4|0:4\nentry-stock=place|paint|1\nrelease=place|1|paint|1|parent\n")
        prefix = (binary, "--headless", "--no-audio", "--demo-package-battle", "--trace-package-battle",
                  "--battle-borg", "example:flight-stick", "--borg-variant", "normal",
                  "--against-borg", "example:jump-stick", "--against-variant", "normal",
                  "--battle-stage", "example:workshop", "--stage-spawns", "west", "east", "--frames", "30")
        for bound in (False, True):
            path.write_text(rules + ("placement-launch=parent|4|2|3|4|1|16384\n" if bound else ""))
            played = run(prefix, cwd=root, capture_output=True, text=True, timeout=25)
            assert played.returncode == 0, played.stderr
            rows = re.findall(r"borg-api: round=0 tick=(\d+) actor=0 move=place event=([\w-]+) "
                              r"frame=\d+ object=(\d+) recipient=\d+ value=(\d+)", played.stderr)
            names = ["start", "marker", "debit"]
            if bound:
                names.append("placement-pose-launch")
            names += ["emit", "placement-published", "complete", "placement-closed", "stock-returned", "retire"]
            assert [row[1] for row in rows] == names, rows
            events = {kind: (int(tick), int(object_id), int(value)) for tick, kind, object_id, value in rows}
            born, object_id, hp = events["placement-published"]
            assert hp == 7 and object_id > 0 and events["emit"][:2] == (born, object_id), rows
            if bound:
                assert events["placement-pose-launch"] == (born, object_id, (4 << 8) | 1), rows
            assert events["debit"] == (born, 0, 1), rows
            assert events["placement-closed"][:2] == (born+8, object_id), rows
            assert events["stock-returned"] == (born+9, object_id, 2), rows
            assert events["retire"][:2] == (born+10, object_id), rows
            assert "shots=1 hits=0" in played.stderr, played.stderr


if __name__ == "__main__":
    args = ArgumentParser(description=__doc__)
    args.add_argument("binary", type=Path)
    smoke(args.parse_args().binary)
    print("Authored placement: default and split-pose launch, shared shape publication, stock and cell return PASS")

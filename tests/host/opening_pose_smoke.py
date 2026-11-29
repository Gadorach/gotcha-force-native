"""Check actual paid markers and the standalone roster opening-pose path."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

from tools.analyze import retail_remote_launch_basis as basis
from tools.analyze import retail_remote_receiver_binding as receivers
from tools.extract.portable_stage_example import prepare_stage


LAUNCH_BASIS = "gg4e08-remote-launch-basis.json"
LAUNCH_SHA256 = "2e8384f22c489d8a9c35cf179a11cc81c156529eafc41190013756454ea83e74"


def markers(executable, packages, art):
    observations = basis.s.read_metadata(basis.s.MAPS / LAUNCH_BASIS, LAUNCH_SHA256)
    binding = basis.s.read_metadata(basis.s.MAPS / basis.BINDING, basis.PRIOR[basis.BINDING])
    proc = run([executable, "--installed-opening-pose", packages, art], capture_output=True, text=True, timeout=45)
    assert proc.returncode == 0 and not proc.stderr, proc.stderr
    report = receivers.Report(proc.stdout, 12_000)
    receivers.check_joint_rows(report, binding["rigs"], "package-receiver")
    report.take("package-opening-controls", ("seam", "restart", "reentry", "invalid-frame", "stale-view"))
    for native, source in zip(observations["installed_paid_markers"], binding["native_installed_launch_comparison"], strict=True):
        arm = native["arms"][-1]
        report.take("package-receiver-launch", (native["marker_visit"], 7 if native["marker_visit"] == 2 else 6,
                                                source["point_slot"], source["direction_slot"],
                                                *arm["point_bits"], *arm["direction_bits"]))
    report.done()


def hosted(executable, packages, ground_pose=False, tau_scale=False):
    with TemporaryDirectory(prefix="gf-opening-pose-",
                            dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as scratch:
        root = Path(scratch)
        for model in ("gg4e08-000a", "gg4e08-0107", "gg4e08-0807"):
            copytree(packages / model, root / "borgs" / model)
        prepare_stage(root)
        roster = root / "pose.roster"
        base = ("GFROSTER 1\nstage=example:workshop\n"
                "fighter=0|gg4e08:0107|normal|west\n"
                "fighter=1|gg4e08:000a|normal|east\n"
                "fighter=0|gg4e08:0807|normal|west-outer\n")
        profile = root / "borgs/gg4e08-0107/gameplay.txt"
        tau_profile = root / "borgs/gg4e08-0807/gameplay.txt"
        original = profile.read_bytes()
        original_tau = tau_profile.read_bytes()
        assert b"idle-wrap=" not in original
        command = [executable, "--battle-roster", roster, "--headless", "--no-audio",
                   "--demo-package-battle", "--trace-package-battle", "--frames", "18"]

        def play(rows, clip_row=b"", tau_row=b""):
            roster.write_text(base + rows)
            profile.write_bytes(original + clip_row)
            tau_profile.write_bytes(original_tau + tau_row)
            return run(command, cwd=root, capture_output=True, text=True, timeout=45)

        legacy = play("")
        opted = play("opening-pose=1|0|9\n", b"idle-wrap=end-exclusive\n")
        assert legacy.returncode == opted.returncode == 0, (legacy.stderr, opted.stderr)
        assert "borg-opening-pose:" not in legacy.stderr, legacy.stderr
        assert "borg-opening-pose: actor=0 heading=0 idle-frame=9" in opted.stderr, opted.stderr
        releases = [re.findall(r"borg-api: round=0 tick=(\d+) actor=0 move=set-bomb event=placement-pose-launch "
                               r"frame=1 object=\d+ recipient=\d+ value=1025", result.stderr) for result in (legacy, opted)]
        assert releases[0] == releases[1] and len(releases[0]) == 1, releases
        refused = play("opening-pose=1|0|116\n", b"idle-wrap=end-exclusive\n")
        assert refused.returncode and "opening idle frame outside the initial bound idle period" in refused.stderr, refused.stderr
        if ground_pose:
            rows = (b"idle-wrap=end-exclusive\n"
                    b"ground-pose=flat-legs-v1|15.86|40|10\n"
                    b"ground-leg=14|15|16|-2|3|1|2|3\n"
                    b"ground-leg=17|18|19|-2|3|1|2|3\n")
            valid = play("opening-pose=1|0|9\n", rows)
            assert valid.returncode == 0, valid.stderr
            assert re.findall(r"borg-api: round=0 tick=(\d+) actor=0 move=set-bomb event=placement-pose-launch "
                              r"frame=1 object=\d+ recipient=\d+ value=1025", valid.stderr) == releases[0], valid.stderr
            failed = play("opening-pose=1|0|9\n", rows.replace(b"17|18|19", b"17|19|18"))
            assert failed.returncode and "ground legs must bind exact terminal rig chains" in failed.stderr, failed.stderr
        if tau_scale:
            scale = b"idle-wrap=end-exclusive\nidle-joint-translation-scale=0:0|1|0.92300928\n"
            accepted = play("opening-pose=3|0|17\n", tau_row=scale)
            assert accepted.returncode == 0 and "actor=2 heading=0 idle-frame=17" in accepted.stderr, accepted.stderr
            unchanged = re.findall(r"borg-api: round=0 tick=(\d+) actor=0 move=set-bomb event=placement-pose-launch "
                                   r"frame=1 object=\d+ recipient=\d+ value=1025", accepted.stderr)
            assert unchanged == releases[0], unchanged
            bad_joint = play("", tau_row=scale.replace(b"|1|", b"|31|"))
            assert bad_joint.returncode and "idle translation joint outside the exact rig" in bad_joint.stderr, bad_joint.stderr


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    for arg in ("marker_test", "host", "packages", "art"):
        parser.add_argument(arg, type=Path)
    parser.add_argument("--ground-pose", action="store_true", help="also check the authored flat-leg package")
    parser.add_argument("--tau-scale", action="store_true", help="check the scoped Tau idle scale and live receivers")
    opts = parser.parse_args()
    markers(opts.marker_test.resolve(strict=True), opts.packages.resolve(strict=True), opts.art.resolve(strict=True))
    if opts.tau_scale:
        proc = run([opts.marker_test.resolve(strict=True), "--installed-idle-joint-scale", opts.packages, opts.art],
                   capture_output=True, text=True, timeout=45)
        assert proc.returncode == 0 and not proc.stderr, proc.stderr
        assert re.findall(r"native-tau-current: (\d+) (\d+) ", proc.stdout) == [("128", "25"), ("129", "26")], proc.stdout
    hosted(opts.host.resolve(strict=True), opts.packages.resolve(strict=True), opts.ground_pose, opts.tau_scale)
    print("Opening pose: actual paired markers, idle seam, restart, reentry and roster admission PASS")
    if opts.ground_pose:
        print("Ground pose: authored package and foreign rig refusal PASS")
    if opts.tau_scale:
        print("Idle joint scale: authored Tau scope, live receiver timing and foreign joint refusal PASS")

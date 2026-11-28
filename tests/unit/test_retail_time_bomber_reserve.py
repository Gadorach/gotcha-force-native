"""Only the opted-in normal melee package can carry these dormant entry operands."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_time_bomber_reserve as reserve
from tools.extract.retail_borg_roster import convert


BASE = (b"GFBORG-GAMEPLAY 1\nvariant=normal\nhealth=220\n"
        b"part-record=right-hand|7|1\npart-record=left-hand|11|2\nmelee=opening-slash|9|14|88|38|52|44|12\n")
SOURCE = {"variant": 0, "cost": 220, "member_sha256": reserve.MEMBER_SHA256,
          "receipt_sha256": reserve.EVIDENCE_SHA256, "initial_stock": [10, 3]}


class TimeBomberReserveTest(unittest.TestCase):
    def test_exact_opt_in_adds_no_release(self):
        meta = {"retail_behavior_verified": False}
        for model, source in ((reserve.MODEL, None), (0x0107, SOURCE), (0x0807, SOURCE)):
            self.assertEqual(reserve.bind(model, -1, "", BASE, meta, source), BASE)
        self.assertEqual(reserve.bind(reserve.MODEL, reserve.MEMBER, reserve.MEMBER_SHA256, BASE, meta, SOURCE),
                         BASE+reserve.ROWS)
        self.assertEqual(meta["time_bomber_reserve_test"], SOURCE)
        self.assertFalse(meta["retail_behavior_verified"])

    def test_parts_variant_member_and_reuse_are_checked(self):
        for rows, digest, source in (
            (BASE.replace(b"variant=normal", b"variant=alternate"), reserve.MEMBER_SHA256, SOURCE),
            (BASE.replace(b"left-hand|11|2", b"left-hand|9|2"), reserve.MEMBER_SHA256, SOURCE),
            (BASE, "", SOURCE), (BASE+reserve.ROWS, reserve.MEMBER_SHA256, SOURCE),
            (BASE, reserve.MEMBER_SHA256, {**SOURCE, "initial_stock": [10, 4]}),
        ):
            meta = {}
            with self.assertRaisesRegex(ValueError, "exact normal Time Bomber"):
                reserve.bind(reserve.MODEL, reserve.MEMBER, digest, rows, meta, source)
            self.assertFalse(meta)

    def test_source_receipt_and_extractor_preconditions(self):
        raw = (Path(__file__).resolve().parents[2]/reserve.EVIDENCE).read_bytes()
        self.assertEqual(reserve.sha256(raw).hexdigest(), reserve.EVIDENCE_SHA256)
        entry = json.loads(raw)["original_declared_delivery"]
        self.assertEqual((entry["incoming_hp"], entry["incoming_stock"], entry["incoming_cached_future_ko_cost"]),
                         (220, [10, 3], 220))
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            with self.assertRaisesRegex(ValueError, "requires --ko-force-cost-test"):
                convert(None, None, None, root/"out", time_bomber_reserve_test=True)
            with self.assertRaises(FileExistsError):
                convert(None, None, None, root, time_bomber_reserve_test=True)

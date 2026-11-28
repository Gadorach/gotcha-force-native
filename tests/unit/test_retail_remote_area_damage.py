"""Keep loaded area power, actual recipients and writer effects separate."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_area_damage as damage


class RemoteAreaDamageTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((damage.s.MAPS / "gg4e08-remote-area-damage.json").read_bytes())
        cls.hits = cls.receipt["cases"]

    def test_exact_receiver_route_and_writer(self):
        self.assertEqual([hit["receiver_registry_ordinal"] for hit in self.hits], [13, 19, 9, 1])
        self.assertEqual([hit["body_only_registry_ordinal"] for hit in self.hits], [12, 18, None, 1])
        self.assertEqual([hit["raw_power"] for hit in self.hits], [20]*4)
        self.assertEqual([hit["write"]["requested"] for hit in self.hits], [4, 4, 4, 17])
        self.assertEqual([hit["write"]["removed"] for hit in self.hits], [4, 4, 1, 17])
        sibling = self.hits[2]
        self.assertEqual((sibling["actual_seat"], sibling["defender_bank_seat"], sibling["credit_seat"]), (None, 1, 1))
        self.assertIsNone(sibling["amount"]["observed_pre_matchup_bits"])
        self.assertNotIn("matchup", sibling["amount"]["factor_bits"])
        self.assertEqual(sibling["write"]["body_received"], 0)

    def test_controls_distinguish_amount_from_body_credit(self):
        for i, hit in enumerate(self.hits):
            controls = {a["control"]: a["requested"] for a in hit["discarded_amount_controls"]}
            self.assertEqual(len(controls), 8)
            self.assertEqual(controls["quarter-exemption"], 17)
            self.assertEqual(controls["receiver-tier-two"], 2 if i < 3 else 8)
            self.assertEqual(controls["tier-two-exempt"], hit["write"]["requested"])
            self.assertEqual(controls["zero-raw-power"], 0)
        low = self.hits[-1]["discarded_low_hp_write"]
        self.assertEqual((low["defender_hp_mirror"], low["hp_before"], low["requested"], low["removed"]), (180, 1, 17, 1))
        self.assertEqual((low["opponent_credit"], low["ally_credit"], low["body_received"]), (17, 0, 17))
        with self.assertRaisesRegex(ValueError, "HP clamp"):
            tracer = damage.Report("remote-damage-write: 8 1 1 17 0 1 0 1 3 180", 128)
            damage.read_writer(tracer, 8, 1, 1, 17, 180, 17, 0, 17)

    def test_prior_pin_and_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], damage.PRIOR)
        for name, digest in damage.PRIOR.items():
            self.assertEqual(sha256((damage.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                damage.export(None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")

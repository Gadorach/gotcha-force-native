"""Guard shared visual submissions against silent changes in the carrier."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import native_recipient_effect_ledge as fx


class NativeRecipientEffectLedgeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((fx.s.MAPS/"gg4e08-native-size-recipient-effect.json").read_bytes())
        cls.carrier = fx.s.read_metadata(fx.s.MAPS/fx.CARRIER, fx.PRIOR[fx.CARRIER])

    def test_visual_clock_and_draws_do_not_replace_carrier_custody(self):
        r = self.receipt
        self.assertEqual(r["prior_receipts"], fx.PRIOR)
        self.assertEqual(r["unchanged_carrier_report_sha256"], self.carrier["powered_report_sha256"])
        row = r["installed_effect"]
        self.assertEqual((row["reservation"], row["anchor_visit"], row["second_wave_visit"],
                          row["hidden_visit"], row["return_visit"]), (36, 37, 52, 67, 68))
        self.assertEqual((row["first_wave_draws"], row["second_wave_draws"]), (2, 2))
        stopped = self.carrier["carrier"]["geometry"]
        self.assertEqual(stopped["closed_slot_return_visit"], 39)
        self.assertNotEqual(row["anchor"], stopped["carrier_terminal_position"])
        self.assertEqual(r["authored_binding"]["shared_records"], 3)

    def test_changed_carrier_and_existing_output_refused(self):
        with self.assertRaisesRegex(ValueError, "altered the authored carrier"):
            fx.decode("installed-recipient-effect: incomplete\n", self.carrier)
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"already-there"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                fx.export(None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")

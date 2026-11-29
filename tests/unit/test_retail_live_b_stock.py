"""Keep live checks, refill, paid requests and the unavailable opening separate."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_b_stock as stock


class RetailLiveBStockTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.proof = json.loads((stock.s.MAPS/"gg4e08-live-b-stock.json").read_bytes())

    def test_two_stock_modes_and_pre_refill_press_control(self):
        r = self.proof
        self.assertEqual(r["prior_receipts"], stock.PRIOR)
        self.assertEqual((r["matched_world_visits"], r["paid_factory_requests"], r["admitted_carriers"]), (2700, 24, 0))
        tao, gold, no_press = r["cases"]
        self.assertEqual((tao["mode"], tao["paid_factory_visits"], tao["stock_restored_visits"]), (1, [23, 63, 731], [324, 623]))
        self.assertEqual((gold["mode"], gold["empty_check_visits"], gold["failed_debit_visits"]), (0, [612, 831], [621]))
        self.assertEqual(gold["stock_restored_visits"], no_press["stock_restored_visits"])
        self.assertEqual(gold["stock_restored_visits"], [833])
        self.assertEqual(gold["paid_factory_visits"], no_press["paid_factory_visits"]+[840])
        self.assertTrue(no_press["press_before_refill_suppressed"])
        self.assertEqual(r["kung_fu_master_opening_stop"]["write_pc"], "800BDA08")

    def test_malformed_wire_or_existing_output_refuses(self):
        with self.assertRaisesRegex(ValueError, "opening scope"):
            stock.decode("", 1, False, [])
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                stock.export(None, None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")

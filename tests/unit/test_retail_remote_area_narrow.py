"""Pin the loaded Remote geometry result without inferring a second-hit ban."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_area_narrow as remote


class RemoteAreaNarrowTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((remote.s.MAPS / "gg4e08-remote-area-narrow.json").read_bytes())
        cls.joined = json.loads((remote.s.MAPS / remote.CASCADE).read_bytes())
        cls.prior = json.loads((remote.s.MAPS / "gg4e08-remote-area-policy.json").read_bytes())

    def test_both_terminal_choices_use_the_same_narrow_rejection(self):
        ordinary, commanded = self.receipt["cases"]
        self.assertEqual(ordinary["case"], "all-resources")
        self.assertEqual(commanded["case"], "fresh-x-at-zero-hp")
        self.assertEqual(ordinary["second_area_token"], commanded["second_area_token"])
        self.assertEqual(ordinary["published_visits"], commanded["published_visits"])
        self.assertEqual([row["visit"] for row in ordinary["published_visits"]], list(range(7, 23)))
        seats = self.receipt["receiver_registry_seats"]
        for row in ordinary["published_visits"]:
            self.assertEqual(row["relationship_and_broad_mask"], row["capsule_kernel_mask"])
            mask = int(row["capsule_kernel_mask"], 16)
            contacts = [seat for i, seat in enumerate(seats) if mask & (1 << i)]
            self.assertEqual(contacts, [0]*4 + [1]*4)
            self.assertEqual((row["sphere_kernel_mask"], row["narrow_accepted_mask"], row["hp_writes"]),
                             ("00000", "00000", 0))

    def test_original_positive_and_same_inlet_geometry_fork(self):
        first = self.receipt["first_area_control"]
        self.assertEqual((first["token"], first["sphere_kernel_mask"], first["narrow_accepted_mask"]),
                         (3, "00002", "00002"))
        fork = self.receipt["shifted_second_area_control"]
        self.assertEqual((fork["visit"], fork["token"], fork["seat"]), (19, 4, first["seat"]))
        self.assertEqual((fork["hp_before"], fork["hp_requested"], fork["hp_after"], fork["hp_writes"]),
                         (first["hp_after"], 17, 146, 1))
        self.assertEqual(fork["changed_fields"], ["published sphere current center", "published sphere previous center"])
        self.assertNotEqual(fork["unshifted_center_bits"], fork["shifted_center_bits"])

    def test_report_requires_all_observed_narrow_samples(self):
        samples = []
        first = self.receipt["first_area_control"]
        shift = self.receipt["shifted_second_area_control"]
        for arm, case in zip((0, 4), self.receipt["cases"], strict=True):
            for row in case["published_visits"]:
                fields = (arm, row["visit"], row["radius_bits"], row["relationship_and_broad_mask"],
                          row["sphere_kernel_mask"], row["capsule_kernel_mask"], row["narrow_accepted_mask"])
                samples.append("remote-narrow-visit: " + " ".join(map(str, fields)))
                if row["visit"] == 8:
                    samples.append(f"remote-narrow-first: {arm} 8 {first['sphere_kernel_mask']} "
                                   f"{first['capsule_kernel_mask']} {first['narrow_accepted_mask']}")
                if row["visit"] == 19 and arm == 0:
                    center = " ".join(shift["unshifted_center_bits"] + shift["shifted_center_bits"])
                    samples.append(f"remote-narrow-shift: {center} 4 0 163 17 146")
        text = "\n".join(samples)
        self.assertEqual(remote.decode_observations(text, self.prior, self.joined), self.receipt["cases"])
        for wrong in ("\n".join(samples[1:]), text.replace("30B85 00000", "30B85 00001", 1),
                      text.replace("163 17 146", "163 0 163"), text + "\n" + samples[-1]):
            with self.assertRaises(ValueError):
                remote.decode_observations(wrong, self.prior, self.joined)

    def test_lineage_report_budget_and_no_overwrite(self):
        for name, digest in self.receipt["prior_receipts"].items():
            self.assertEqual(sha256((remote.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with self.assertRaisesRegex(ValueError, "extent"):
            remote.decode("x"*16_385, self.prior, self.joined)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep.json"
            path.write_text("keep")
            with self.assertRaises(FileExistsError):
                remote.export(None, None, None, None, path)
            self.assertEqual(path.read_text(), "keep")

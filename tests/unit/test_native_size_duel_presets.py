"""Check deterministic author presets and their standalone host witness."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import native_size_duel_presets as witness
from tools.extract import native_size_duels as presets


class NativeSizeDuelPresetsTest(unittest.TestCase):
    def test_writer_is_text_only_and_refuses_overwrites(self):
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"duels"
            presets.prepare(output)
            files = sorted(output.iterdir())
            self.assertEqual([p.name for p in files], [f"{model}-vs-sasuke.gfsd" for model, _, _ in presets.cohort.MODELS])
            for path, (model, _, steps) in zip(files, presets.cohort.MODELS, strict=True):
                text = path.read_text()
                self.assertEqual(text, presets.preset(f"gg4e08:{model}", steps))
                self.assertIn("receiver=gg4e08:000a|normal\n", text)
                self.assertIn(f"cast=size-contact=duel-size-orb|{steps}\n", text)
            before = [p.read_bytes() for p in files]
            with self.assertRaises(FileExistsError):
                presets.prepare(output)
            self.assertEqual(before, [p.read_bytes() for p in files])

    def test_desktop_receipt_keeps_slot_return_and_base_refusals_separate(self):
        r = json.loads((witness.s.MAPS/"gg4e08-native-size-duel-presets.json").read_bytes())
        self.assertEqual(r["prior_cohort_sha256"], presets.SHA256)
        self.assertTrue(all(r[k] for k in ("mismatched_pair_refused_before_host", "picker_refused_before_host",
                                           "plain_receiver_match_started", "base_package_bytes_unchanged")))
        self.assertEqual([c["steps"] for c in r["cases"]], [1, -1, 2, -2])
        for case in r["cases"]:
            self.assertEqual([e["tick"] for e in case["events"]], [30, 30, 30, 36, 36, 39])
        with self.assertRaisesRegex(ValueError, "paid zero-HP"):
            witness.decode("")

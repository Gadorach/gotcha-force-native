"""Keep roster camera inputs separate from live follow and renderer claims."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_battle_camera_operands as camera


class RetailBattleCameraOperandsTest(unittest.TestCase):
    def test_static_scope_and_exact_normal_sample_rows(self):
        r = json.loads((camera.s.MAPS/"gg4e08-normal-camera-operands.json").read_bytes())
        self.assertEqual((r["normal_actors"], r["distinct_operand_rows"]), (206, 42))
        self.assertEqual(r["selected_spec_records"], {"0": 200, "1": 5, "2": 1})
        self.assertEqual(r["dispatch"]["entries"], [f"{pc:08X}" for pc in camera.DISPATCH])
        self.assertEqual(r["copy"], {"spec_offset": 0xB8, "actor_offset": 0x88C, "word_count": 14, "first_load": "8005677C"})
        self.assertIn("not a scheduled camera", r["scope"])
        for borg, expected in (("gg4e08:0a00", (200, 550, 700)), ("gg4e08:0b00", (200, 500, 600)),
                               ("gg4e08:0500", (900, 2200, 2600))):
            row = r["controls"][borg]
            self.assertEqual(tuple(row[k] for k in ("target_height", "minimum_distance", "maximum_distance")), expected)

    def test_refuses_overwriting_existing_output(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp)/"existing"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                camera.export(None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")

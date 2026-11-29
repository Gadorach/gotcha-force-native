"""Write four pair-scoped authored size presets without copying game assets."""
import argparse
from pathlib import Path

from tools.analyze import native_size_carrier_cohort as cohort

RECEIPT = "gg4e08-native-size-carrier-cohort.json"
SHA256 = "74a8555f25cb095397b01cca8b418b4995199adb9786eaa8ce9710251b854dfc"


def preset(caster, steps):
    return f"""GFSIZEDUEL 1
# Authored size lab; not an original moveset or an installed package edit.
caster={caster}|normal
receiver=gg4e08:000a|normal
cast=stock=duel-size-stock|2|600
cast=projectile=duel-size-orb|orb|1|15|0|0|0|50|30|0|ignore-floor
cast=origin=duel-size-orb|7|-10|0|90|fixed
cast=size-contact=duel-size-orb|{steps}
cast=size-carrier=duel-size-orb|sphere-sweep-v1|45|5|3|2|50|3
cast=move=duel-size-cast|x|11|grounded|24|4:1
cast=release=duel-size-cast|18|duel-size-stock|1|duel-size-orb
receive=size-receiver=14|16|18|none|0.70,0.81,1,1.40,1.80
receive=area-receiver-sphere=2|0|-14|0|22|0
receive=scaled-ground-drop-limit=entering-scale-v1|40
"""


def prepare(output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("refusing to overwrite size duel output")
    repo = Path(__file__).resolve().parents[2]
    resolved = output.resolve()
    if resolved.is_relative_to(repo) and not resolved.is_relative_to(repo/"local"):
        raise ValueError("in-repository size duel output must stay under local/")
    verified = cohort.s.read_metadata(cohort.s.MAPS/RECEIPT, SHA256)
    rows = [(row["caster"], row["detached_source_key"], row["size_steps"])
            for row in verified["installed_cases"] if row["case"]=="allowed"]
    if rows!=[("gg4e08:"+model, key, steps) for model, key, steps in cohort.MODELS]:
        raise ValueError("qualified installed size-duel rows changed")
    output.mkdir(parents=True, exist_ok=False)
    for caster, _, steps in rows:
        with (output/f"{caster[7:]}-vs-sasuke.gfsd").open("xb") as stream:
            stream.write(preset(caster, steps).encode("ascii"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    try:
        prepare(parser.parse_args().output)
    except (OSError, ValueError) as error:
        parser.exit(2, f"{error}\n")

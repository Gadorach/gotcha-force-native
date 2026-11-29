"""Compare the portable size lease against the pinned detached type-60 receipts."""
import argparse
from pathlib import Path
from subprocess import run

from tools.analyze import retail_type60_refresh as refresh


scale, vm = refresh.scale, refresh.vm
SCALE_RECEIPT = "gg4e08-type60-scale.json"
REFRESH_RECEIPT = "gg4e08-type60-refresh.json"
REFRESH_SHA256 = "111ef149f789b7a12a3336b2124469a8ad7fa00c33a07866409c2e310ae58dc1"
DELTAS = {"gg4e08:0902": 1, "gg4e08:0909": 2, "gg4e08:0907": -1, "gg4e08:090c": -2}


def profile_words(image):
    # Only the applied-scale column is part of this comparison.
    scale.steps(image)
    table = vm.beam.word(image, 0x804339E0, "data")
    return [image.read(table+12*i, 4, "data").hex().upper() for i in range(32)]


def detached_packet(singles, repeats):
    if len(singles)!=20 or len(repeats)!=10:
        raise ValueError("detached size receipt extent")
    for row in singles:
        excluded = row["case"]=="receiver-mask-refused"
        lo, hi = (4, 24) if excluded else (8, 31)
        bits = row["float_bits"]
        yield (lo, hi, row["raw_size_index_before"], int(excluded), DELTAS[row["borg"]],
               row["queued_signed_delta"], row["raw_size_index_after"], row["clamped_size_index_after"],
               row["temporary_size_offset_after"], row["timer_after_scene"],
               bits["applied_before_and_after_scene"], bits["target_after_scene"], bits["applied_on_first_tick"],
               bits["applied_before_expiry"], bits["applied_on_expiry_tick"], bits["applied_after_return"])
    for row in repeats:
        bits = row["float_bits"]
        second = row["second_caster"]
        yield (DELTAS[row["first_caster"]], 0 if second is None else DELTAS[second], row["pre_second_isolated_ticks"],
               row["timer_before_final_pass"], row["consumer_calls_in_final_scene_pass"], row["final_pass_signed_delta"],
               row["temporary_offset_after_final_pass"], row["size_index_after_final_pass"], row["timer_after_final_pass"],
               bits["applied_before_and_after_final_pass"], bits["target_after_final_pass"], row["timer_after_next_size_tick"],
               bits["applied_on_next_size_tick"], bits["applied_after_expiry_and_return"])


def compare(dol, native):
    image = vm.DolImage(vm.read_bounded(dol, 8 << 20), vm.SOURCE_SHA256)
    singles = vm.read_metadata(vm.MAPS/SCALE_RECEIPT, refresh.SCALE_SHA256)
    repeats = vm.read_metadata(vm.MAPS/REFRESH_RECEIPT, REFRESH_SHA256)
    packet = [profile_words(image), *detached_packet(singles["cases"], repeats["cases"])]
    result = run([native.resolve(strict=True), "--detached-size"],
                 input="".join(" ".join(map(str, row))+"\n" for row in packet),
                 capture_output=True, text=True, timeout=20)
    if (result.returncode or result.stderr or
            result.stdout!="Size lease: 20 detached single contacts and 10 repeat cases PASS\n"):
        raise ValueError(f"portable detached size lease did not match: {result.stderr.strip()}")
    print(result.stdout.strip())


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dol", type=Path)
    parser.add_argument("native", type=Path)
    compare(**vars(parser.parse_args()))

"""Summarize source flight labels, bound parts and remaining visual gaps per Borg."""
from argparse import ArgumentParser
from collections import Counter, defaultdict
import json
from pathlib import Path

TRIBES = ("Ninja", "Gun", "Knight", "Girl", "Machine", "Dragon", "Musha", "Knuckle",
          "Wizard", "Nurse", "Idol", "Bug", "Demon", "Hero", "Wing", "Angel",
          "Tank", "Air", "Fortress", "Death")
ROLES = ("long-range", "short-range", "speed", "all-round", "support")
KNOWN_GAPS = {
    "gg4e08:0700": "video: B shuriken, X spinning slash and contact sword-slash arcs not bound; "
                  "X request/shape planner exists but live battle binding remains open",
}


def fields(path):
    if not path.is_file():
        return {}
    return dict(line.split("=", 1) for line in path.read_text(encoding="ascii").splitlines()
                if "=" in line and not line.startswith("#"))


def movement_types(index):
    profiles = (index.get("movement_operands") or {}).get("profile_candidates") or ()
    kinds = sorted({p.get("movement_type") for p in profiles if p.get("movement_type") is not None})
    return kinds


def inspect(folder):
    name = fields(folder / "borg.manifest").get("name", folder.name)
    catalog = fields(folder / "catalog.txt")
    index = json.loads((folder / "source-index.json").read_bytes())
    gameplay = (folder / "gameplay.txt").read_text(encoding="ascii") if (folder / "gameplay.txt").is_file() else ""
    lines = gameplay.splitlines()
    model = int(index["id"].split(":")[1], 16)
    parts = index.get("model_parts") or {}
    defaults = [(p["joint"], p["record"]) for p in parts.get("default_candidates", ())]
    bound = set()
    mounts = set()
    for line in lines:
        if line.startswith("part-record="):
            fields_ = line.split("=", 1)[1].split("|")
            bound.add((int(fields_[1]), int(fields_[2])))
        elif line.startswith("body-mount="):
            fields_ = line.split("=", 1)[1].split("|")
            mounts.add((int(fields_[1]), int(fields_[0])))
    used = {record for _, record in bound | mounts}
    extra = [tuple(row) for row in parts.get("raw_rows", ())
             if row[2] in (2, 3, 4) and row[0] not in used and row[0] not in {r for _, r in defaults}]
    receipt = ((index.get("basic_shot_battle_test") or index.get("basic_melee_battle_test") or {}))
    repaired = [p["record"] for p in receipt.get("default_hand_parts", ())]
    return {
        "model": model, "id": index["id"], "name": name, "tribe": int(catalog["tribe"].rsplit("-", 1)[1]),
        "number": int(catalog["collection-number"]), "role": catalog["combat-role"],
        "jump": catalog["display-jump"], "raw_jump": index.get("raw_jump_display"),
        "movement": movement_types(index), "installed": bool(gameplay),
        "defaults": defaults, "bound": sorted(bound), "mounts": sorted(mounts),
        "repaired": repaired, "extra": extra,
        "moves": [line.split("=", 1)[1].split("|")[0] for line in lines if line.startswith("move=")],
        "flags": [line.split("=", 1)[0] for line in lines
                  if line.startswith(("fly-toggle=", "cruise-boost=", "air-meter=", "air-jump-points=",
                                      "air-action-budget=", "trailing-chain=", "ground-pulse=",
                                      "body-motion=", "dash-policy="))],
    }


def movement_label(kinds):
    return "+".join(map(str, kinds)) if kinds else "unresolved"


def native_status(row):
    if not row["installed"]:
        return "No battle package"
    flags = set(row["flags"])
    parts = []
    if "fly-toggle" in flags:
        parts.append("experimental X Fly toggle")
    if "cruise-boost" in flags:
        parts.append("static-cruise boost")
    if row["movement"] == [2]:
        parts.append("glide/air-budget profile; default toggled flight not bound")
    if "air-meter" in flags:
        parts.append("metered lift/dash")
    if row["movement"] == [4]:
        parts.append("Dragon family budget; full flight recovery open")
    if row["movement"] == [5]:
        parts.append("alternate Dragon movement; native budget only")
    if any(x.startswith("body-motion=static-grounded") for x in row["flags"]):
        parts.append("static-grounded body")
    if not parts:
        parts.append("ordinary grounded/jump movement" if row["movement"] == [0] else
                     "native grounded profile")
    return "; ".join(parts)


def gap(row):
    gaps = []
    if row["repaired"]:
        gaps.append("V43 default-part repair applied")
    unbound = [pair for pair in row["defaults"] if pair not in set(row["bound"]) | set(row["mounts"])]
    if unbound:
        if row["installed"]:
            gaps.append("unbound default records " + ",".join(f"{j}:{r}" for j, r in unbound))
        else:
            gaps.append("no battle package")
    if row["extra"]:
        gaps.append("unbound secondary source rows " + ",".join(str(x[0]) for x in row["extra"]))
    if row["installed"] and row["movement"] in ([2], [4], [5], [3], [6]) and "fly-toggle" not in row["flags"]:
        gaps.append("recovered flight/hover controller not joined")
    if row["id"] in KNOWN_GAPS:
        gaps.append(KNOWN_GAPS[row["id"]])
    return "; ".join(gaps) or "none identified in bound body records"


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("borgs", type=Path)
    parser.add_argument("audit", type=Path)
    parser.add_argument("flight", type=Path)
    args = parser.parse_args()
    rows = []
    for folder in sorted(args.borgs.glob("gg4e08-*")):
        if (folder / "source-index.json").is_file():
            rows.append(inspect(folder))
    rows.sort(key=lambda r: (r["tribe"], r["number"], r["model"]))
    display_counts = Counter(row["jump"] for row in rows)
    role_counts = Counter(row["role"] for row in rows)
    movement_counts = Counter(tuple(row["movement"]) for row in rows)
    installed = sum(row["installed"] for row in rows)
    repaired = sum(bool(row["repaired"]) for row in rows)

    audit = ["# Roster visual/battle audit", "",
             f"Source packages: {len(rows)}; with battle profiles: {installed}; "
             f"default hand/weapon groups repaired: {repaired}.", "",
             "This table is generated from converted source packages. It distinguishes source display "
             "metadata from current native battle support and lists source part rows that remain unbound. "
             "It is not a claim of complete retail visual equivalence.", "",
             "| ID | Borg | Tribe | Role | Display jump | Source movement | Bound/repaired parts | Remaining gaps |",
             "| --- | --- | --- | --- | --- | --- | --- | --- |"]
    for row in rows:
        bound = len(set(row["bound"]) | set(row["mounts"]))
        audit.append(f"| `{row['id']}` | {row['name']} | {TRIBES[row['tribe']]} | {row['role']} | "
                     f"{row['jump']} | {movement_label(row['movement'])} | {bound} | {gap(row)} |")
    audit += ["", "## Known open visual systems from video review", "",
              "- **Cyber Girl Super `0305` / Hyper `030a`**: rear mounted guns/drones are visible only "
              "in their inactive body geometry. The source dependent allocation, deployment cycle and "
              "owner-following remote child state are not joined; no invented drone model or timer is used.",
              "- **Claw Robot `0400` and other Robots**: body-mounted missile/claw child release and "
              "their stock/collision lifecycle are not recovered in the generic battle test.",
              "- **Alien Insect `0207` and wing families**: deployed/flapping versus retracted wings and "
              "airborne pose states are not joined. Source handler-2 part rows are listed per Borg in the table above; "
              "they are not treated as fixed mounts without recovered transforms.",
              "- **Wing/Valkyrie `0a`/`0b`**: source type-2 glide is not enabled in the ordinary picker; "
              "the experimental X Fly test is opt-in only. Wing boosters/flames and full aerial attacks remain open.",
              "- **Dragons `05`**: type-4 flight and type-5 alternate movement, wing flight, breath/flame "
              "and glow effects remain native-authored or unbound.",
              "- **Fortress `0e`**: static-cruise boost profiles do not yet draw recovered booster flames, "
              "glow or weapon children.",
              "- **General effects**: halos, status glows, flames, traveling booster effects, custom "
              "child models and full per-Borg impact/charge effects still require recovered asset/owner bindings.",
              "", "## Summary", "",
              "Displayed jump classification: " + ", ".join(f"{k}={v}" for k, v in sorted(display_counts.items())) + ".",
              "", "Combat role classification: " + ", ".join(f"{k}={v}" for k, v in sorted(role_counts.items())) + ".",
              "", "Source movement candidates: " + ", ".join(
                  f"type {movement_label(list(k))}={v}" for k, v in sorted(movement_counts.items())) + "."]
    args.audit.write_text("\n".join(audit) + "\n", encoding="ascii")

    flight = ["# Flight and jump classification", "",
              "The game displays **combat role** from actor specification byte `+0x1A0` and **jump type** "
              "from `+0x1A3` (interpreted as -1 when 255). These are presentation labels, not movement "
              "controller proof. The source movement candidate is a separate field.", "",
              "| Displayed jump | Count | Borgs |", "| --- | ---: | --- |"]
    for label in sorted(display_counts):
        names = ", ".join(f"`{row['id']}` {row['name']}" for row in rows if row["jump"] == label)
        flight.append(f"| {label} | {display_counts[label]} | {names} |")
    flight += ["", "| Combat role | Count | Borgs |", "| --- | ---: | --- |"]
    for label in ROLES:
        names = ", ".join(f"`{row['id']}` {row['name']}" for row in rows if row["role"] == label)
        flight.append(f"| {label} | {role_counts[label]} | {names} |")
    flight += ["", "## Source movement cohorts", "",
               "These are static source configuration candidates. Types 2, 4 and 5 are the recovered "
               "Wing/Valkyrie glide/fly, Dragon flight and alternate Dragon families. Type 3 includes "
               "additional aircraft and boss handlers; type 6 covers Carrier Helicopter and Flying Saucer. "
               "Types 8/9/11 cover the Fortress cruise profiles; type 10 appears only alongside type 3 "
               "on the ICBM pair. Type 0 is the ordinary grounded/jump family; type 1 covers vehicle/tank "
               "and related ground handlers. No separate hover controller has been qualified yet.", "",
               "| Source type(s) | Count | Borgs |", "| --- | ---: | --- |"]
    for kinds in sorted(movement_counts):
        names = ", ".join(f"`{row['id']}` {row['name']}" for row in rows if tuple(row["movement"]) == kinds)
        flight.append(f"| {movement_label(list(kinds))} | {movement_counts[kinds]} | {names} |")
    flight += ["", "## Current native support", "",
               "- Ordinary jump/air budgets are present on the grounded family; exact per-Borg counts "
               "and dash timings remain as recorded in `docs/borg-gameplay-api.md`.",
               "- The 12 Knight/Robot profiles with `air-meter` use metered ascent/relaunch and dash.",
               "- Nineteen Wing/Valkyrie profiles have an opt-in X Fly test profile; the ordinary picker "
               "still uses their authored budgets until that flight controller is qualified per Borg.",
               "- Six Fortress profiles use the authored `static-cruise` boost body policy.",
               "- Type-2 glide/type-5 alternate movement and unqualified hover floors remain open."]
    args.flight.write_text("\n".join(flight) + "\n", encoding="ascii")


if __name__ == "__main__":
    main()

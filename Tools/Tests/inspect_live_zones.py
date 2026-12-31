"""Read one journey report. Usage: python3 inspect_live_zones.py report.json [days]."""
import json
import math
import sys
from pathlib import Path

def snapshots(data):
    if isinstance(data, dict):
        if {"live_actors", "sites", "regions", "zones", "phase"} <= set(data):
            yield data
        else:
            for value in data.values():
                yield from snapshots(value)
    elif isinstance(data, list):
        for value in data:
            yield from snapshots(value)

def review(data, days):
    frames, errors = {}, []
    for row in snapshots(data):
        key = row["day"], row["phase"]
        if key in frames and frames[key] != row:
            errors.append(f"Conflicting samples for {key}")
        frames[key] = row
    print("| Day | Phase | Region | Goal | Placed | Protected | Expected loss | Actual loss | Available | Gathered | Usable |")
    print("|---:|---|---|---:|---:|---:|---:|---:|---:|---:|---:|")
    previous = {}
    for day in range(1, days + 1):
        baseline = {}
        for phase in ("start", "after_harvest"):
            label = f"Day {day} {phase}"
            sample = frames.get((day, phase))
            if sample is None:
                errors.append(f"{label}: missing snapshot")
                continue
            if not sample["passed"]:
                errors.extend(f"{label}: {e}" for e in sample["errors"] or ["failed"])
            for e in sample["warnings"]:
                print(f"Warning: {label}: {e}", file=sys.stderr)
            for row in sorted(sample["regions"], key=lambda r: r["region"]):
                numbers = [row[k] for k in ("placement_goal", "placed", "protected", "expected_loss",
                                             "actual_loss", "available", "collected", "usable")]
                print("|", " | ".join(map(str, [day, phase, row["region"], *numbers])), "|")
            for zone in sample["zones"]:
                if "receipt_ratio" in zone:
                    ordinary = zone["placed"] - zone["protected"]
                    quota = math.floor(ordinary * zone["receipt_ratio"] + .5) + zone["protected"]
                    if zone["expected_available"] != quota or zone["available"] != quota:
                        errors.append(f"{label}: {zone['zone']} receipt calls for {quota} available")
                if zone["protected_zone"] and zone["actual_loss"]:
                    errors.append(f"{label}: {zone['zone']} protected site lost")
            sites = {s["id"]: s for s in sample["sites"]}
            if len(sites) != sample["live_actors"]:
                errors.append(f"{label}: duplicate or missing ids")
            if phase == "start":
                baseline = sites
                if previous:
                    shared = set(previous).intersection(sites)
                    returned = sum(not previous[k]["available"] and sites[k]["available"] for k in shared)
                    lost = sum(previous[k]["available"] and not sites[k]["available"] for k in shared)
                    print(f"Day {day}: {len(shared)} shared ids, {returned} recovered, {lost} newly lost", file=sys.stderr)
                previous = sites
            elif baseline.keys() != sites.keys():
                errors.append(f"{label}: changed site ids during harvest")
            for k, s in sites.items():
                if s["value_day"] != day or s["pip"] != s["expected_pip"]:
                    errors.append(f"{label}: {k} incorrect daily value")
                if phase == "start" and s["collected"]:
                    errors.append(f"{label}: {k} already collected at fresh day start")
                if phase == "after_harvest" and k in baseline:
                    for field in ("zone", "x", "y", "z", "available", "ground_byte", "plant_byte", "pip"):
                        if baseline[k].get(field) != s.get(field):
                            errors.append(f"{label}: {k} changed {field} during harvest")
    return errors

if __name__ == "__main__":
    report = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8-sig"))
    problems = review(report, int(sys.argv[2]) if len(sys.argv) > 2 else 3)
    for problem in problems:
        print("ERROR:", problem, file=sys.stderr)
    sys.exit(bool(problems))

#!/usr/bin/python3
"""Compares the app's engine with the Ruby one: parity.py <engine-cli> <save.dat> < <output of parity.rb>

Every change is made by both on the same save, and the results have to be equal. Exits with 1 when any differ."""
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import yaml

cli, save = sys.argv[1:]
here = os.path.dirname(os.path.abspath(__file__))


def run(*args):
    return subprocess.run([cli, save, *args], capture_output=True, text=True).stdout


def differences(a, b, path=""):
    if isinstance(a, dict) and isinstance(b, dict):
        for key in a.keys() | b.keys():
            yield from differences(a.get(key, "<missing>"), b.get(key, "<missing>"), f"{path}.{key}")
    elif isinstance(a, list) and isinstance(b, list) and len(a) == len(b):
        for i, (x, y) in enumerate(zip(a, b)):
            yield from differences(x, y, f"{path}[{i}]")
    elif type(a) is not type(b) or a != b:
        yield f"{path}: ruby {str(a)[:80]}, app {str(b)[:80]}"


def check(line):
    expected = json.loads(line)
    status, _, changed = run(*expected["op"]).partition("\n")
    if status != expected["status"]:
        return expected, [f"status: ruby {expected['status']}, app {status}"]
    if status != "success":
        return expected, []
    return expected, list(differences(expected["save"], json.loads(changed)))


failures = 0
statuses = {}
with ThreadPoolExecutor(min(8, os.cpu_count())) as pool:
    for expected, problems in pool.map(check, sys.stdin):
        statuses[expected["status"]] = statuses.get(expected["status"], 0) + 1
        if problems:
            failures += 1
            print("DIFFERS", " ".join(expected["op"]), *problems[:5], sep="\n    ")

with open(os.path.join(here, "..", "data", "catalog.yaml"), encoding="utf-8") as file:
    listed = [name for group in yaml.safe_load(file)["cheats"] for name in group["cheats"]]
if sorted(listed) != run("cheats").split():
    failures += 1
    print("catalog.yaml does not list every cheat once:", sorted(set(listed) ^ set(run("cheats").split())))

print("Writing the save back unchanged:", run("roundtrip").strip())
print(f"{sum(statuses.values())} changes compared {statuses}, {failures} failures")
sys.exit(1 if failures or not statuses else 0)

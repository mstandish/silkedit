#!/usr/bin/python3
"""Converts a YAML (or JSON) file to compact JSON. Used at build time: yaml2json.py <input> <output>"""
import json
import sys

import yaml

with open(sys.argv[1], encoding="utf-8") as source:
    data = yaml.safe_load(source)
with open(sys.argv[2], "w", encoding="utf-8") as target:
    json.dump(data, target, ensure_ascii=False, separators=(",", ":"))

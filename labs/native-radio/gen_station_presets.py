#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate native preset metadata from the existing MDMA Hub select.
Does not resolve, fetch or contact any station. URLs are user-project
metadata; stream compatibility and availability are deliberately unknown."""
import argparse
import json
from html.parser import HTMLParser
from pathlib import Path

CHOICES = [
    ("HUB_NIGHTRIDE", "Nightride"),
    ("HUB_FIP", "FIP"),
    ("HUB_ELECTRO", "FIP Electro"),
    ("HUB_JAZZ", "FIP Jazz"),
    ("HUB_GROOVE", "FIP Groove"),
    ("HUB_CHILL", "Chillsynth"),
    ("HUB_RMF", "RMF FM"),
    ("HUB_DATAWAVE", "Datawave"),
]


class Stations(HTMLParser):
    def __init__(self):
        super().__init__()
        self.active = False
        self.value = None
        self.name = ""
        self.rows = []

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if tag == "select" and attrs.get("id") == "stations":
            assert not self.active
            self.active = True
        if self.active and tag == "option":
            assert self.value is None
            self.value = attrs["value"]
            self.name = ""

    def handle_data(self, data):
        if self.active and self.value is not None:
            self.name += data

    def handle_endtag(self, tag):
        if self.active and tag == "option":
            assert self.value is not None
            self.rows.append((self.name.strip(), self.value))
            self.value = None
        if self.active and tag == "select":
            assert self.value is None
            self.active = False


def generate(html):
    parser = Stations()
    parser.feed(html)
    assert not parser.active and len(parser.rows) == len(CHOICES)
    lines = ["/* Generated from firmware/hub/index.html by gen_station_presets.py; do not edit. */"]
    for (choice, expected), (label, url) in zip(CHOICES, parser.rows):
        assert label == expected and label.isascii() and url.isascii()
        assert url.startswith("https://") and len(url) <= 520
        lines.append(f"{{{choice}, {json.dumps(label)}, {json.dumps(url)}}},")
    assert len({url for _, url in parser.rows}) == len(CHOICES)
    return "\n".join(lines) + "\n"


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--check", action="store_true")
    args = p.parse_args()
    here = Path(__file__).resolve().parent
    html = here.parent.parent / "firmware/hub/index.html"
    out = here / "station_presets.inc"
    contents = generate(html.read_text())
    if args.check:
        assert out.read_text() == contents, "native presets out of sync with Hub"
    else:
        out.write_text(contents)


if __name__ == "__main__":
    main()

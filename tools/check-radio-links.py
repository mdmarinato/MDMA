#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check Hub presets using metadata only. Never request a stream body."""
import argparse
from html.parser import HTMLParser
import json
from pathlib import Path
from urllib.parse import urlsplit
from urllib.request import HTTPRedirectHandler, Request, build_opener

ROOT = Path(__file__).resolve().parents[1]
STATUS = "https://stream.nightride.fm/status-json.xsl"
DIRECTORY = "https://nightride.fm/"
NETWORK = "https://www.radiofrance.com/"
FIP = "https://www.radiofrance.fr/fip"
INFO = "https://www.radiofrance.com/professionnels/regie-publicitaire/fip"
MOUNTS = {"nightride", "chillsynth", "datawave"}
NIGHT = {f"https://stream.nightride.fm/{name}.mp3" for name in MOUNTS}
OTHER = {"https://rs101-krk.rmfstream.pl/rmf_fm"} | {
    f"https://icecast.radiofrance.fr/{name}-midfi.mp3"
    for name in ("fip", "fipelectro", "fipjazz", "fipgroove")
}


class Page(HTMLParser):
    def __init__(self, text):
        super().__init__()
        self.links = set()
        self.presets = []
        self.in_stations = False
        self.feed(text)
        self.close()

    def handle_starttag(self, tag, attrs):
        values = dict(attrs)
        if tag == "select":
            self.in_stations = values.get("id") == "stations"
        elif self.in_stations and tag == "option":
            self.presets.append(values.get("value"))
        elif tag == "a":
            self.links.add(values.get("href"))

    def handle_endtag(self, tag):
        if tag == "select":
            self.in_stations = False


class NoRedirect(HTTPRedirectHandler):
    # A redirected HEAD can otherwise become a GET.
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def read_metadata(url):
    require(url in {STATUS, NETWORK, INFO, DIRECTORY}, "Unknown metadata source")
    req = Request(url, headers={"User-Agent": "MDMA-Radio-Check/1.3 (+https://github.com/mdmarinato/MDMA)"})
    with build_opener(NoRedirect).open(req, timeout=15) as response:
        expected = "application/json" if url == STATUS else "text/html"
        require(response.status == 200 and response.headers.get_content_type() == expected,
                f"Unexpected metadata response for {url}")
        data = response.read(1_048_577)
        require(len(data) <= 1_048_576, "Oversized metadata")
        return data.decode("utf-8")


def check_header(url):
    require(url in OTHER, "Unknown audio endpoint")
    with build_opener(NoRedirect).open(Request(url, method="HEAD"), timeout=15) as response:
        require(response.status == 200 and response.headers.get_content_type() == "audio/mpeg",
                f"Unexpected stream headers for {url}")


def station_paths(status):
    sources = status["icestats"]["source"]
    if isinstance(sources, dict):
        sources = [sources]
    available = {}
    for s in sources:
        if not s.get("listenurl") or s.get("allow-direct-access") is False:
            continue
        path = urlsplit(s["listenurl"]).path
        if s.get("server_type") == "audio/mpeg":
            available[path] = "MPEG listed"
        elif (not s.get("server_type") and not s.get("content-type")
              and s.get("on_demand") == 1 and s.get("listeners") == 0):
            available.setdefault(path, "on demand, idle, format unconfirmed")
    return available


def check(hub, read, head):
    require(len(hub.presets) == 8 and set(hub.presets) == NIGHT | OTHER,
            "Hub preset inventory changed")
    require(FIP in hub.links and FIP in Page(read(NETWORK)).links,
            "Radio France no longer lists the Hub FIP credit")
    require("fip" in read(INFO).lower(), "Missing FIP station information")
    directory = Page(read(DIRECTORY))
    paths = station_paths(json.loads(read(STATUS)))
    results = {}
    for url in hub.presets:
        if url in NIGHT:
            path = urlsplit(url).path
            require(f"?station={path[1:-4]}" in directory.links, f"Station missing from directory for {url}")
            require(path in paths, f"Missing MPEG mount for {url}")
            results[path] = paths[path]
        else:
            head(url)
    return results


def offline(hub):
    # A directory entry may use a different public host. Match the complete
    # mount path and MIME type, never a station name or a partial match.
    sources = [{"listenurl": "http://fixture.test:8000/" + name + ".mp3",
                "server_type": "audio/mpeg"} for name in sorted(MOUNTS)]
    directory = "".join(f'<a href="?station={name}">{name}</a>' for name in MOUNTS)

    def read(url):
        return {DIRECTORY: directory, NETWORK: f'<a href="{FIP}">FIP</a>', INFO: "Fip | Radio France",
                STATUS: json.dumps({"icestats": {"source": sources}})}[url]

    calls = []
    check(hub, read, calls.append)
    require(len(calls) == 5 and set(calls) == OTHER, "Unexpected header checks")
    sources[0].update(server_type=None, on_demand=1, listeners=0)
    require("idle" in check(hub, read, calls.append)["/chillsynth.mp3"], "Idle mount misclassified")
    sources[0].update(server_type="audio/mpeg")
    for bad in ({"server_type": "audio/aac"}, {"allow-direct-access": False},
                {"listenurl": "https://fixture.test/datawave.mp3.old"}):
        original = sources[0]
        sources[0] = dict(original, **bad)
        try:
            check(hub, read, calls.append)
        except ValueError as exc:
            require("Missing MPEG mount" in str(exc), str(exc))
        else:
            raise AssertionError("Invalid provider metadata accepted")
        sources[0] = original


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--live", action="store_true", help="Query public provider metadata and headers")
    args = parser.parse_args()
    hub = Page((ROOT / "firmware/hub/index.html").read_text(encoding="utf-8"))
    offline(hub)
    print("Offline preset and negative metadata fixtures passed.")
    if args.live:
        results = check(hub, read_metadata, check_header)
        print("Radio France lists the FIP credit and serves its alternate information page.")
        for path, status in sorted(results.items()):
            print(path, status)
        print("5 MPEG headers confirmed. No audio or device test.")

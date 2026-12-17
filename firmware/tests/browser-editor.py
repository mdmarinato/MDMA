#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check the standalone editor without a server, network or MIDI device."""
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from playwright.sync_api import sync_playwright

EDITOR = Path(__file__).resolve().parents[2] / "docs" / "backup.html"


def check(engine, folder):
    options = {"executable_path": os.environ["CHROMIUM"]} if engine.name == "chromium" and os.getenv("CHROMIUM") else {}
    browser = engine.launch(headless=True, **options)
    page = browser.new_page(viewport={"width": 1200, "height": 860})
    errors = []
    page.on("pageerror", lambda err: errors.append(str(err)))
    url = "http://127.0.0.1/backup.html"
    page.route("**/*", lambda route: route.abort())
    page.route(url, lambda route: route.fulfill(path=EDITOR, content_type="text/html"))
    page.goto(url)
    page.context.set_offline(True)
    page.click("#add")
    page.click("#upgrade")
    page.select_option("#bank", "7")
    page.locator("#macros input").nth(0).fill("5")
    page.locator("#macros input").nth(1).fill("16")
    page.click("#euclid")
    assert page.locator("#grid div").first.locator("[aria-pressed=true]").count() == 5
    page.click("#phrase")
    assert page.locator("#bank").input_value() == "12"
    assert page.locator("#bars").input_value() == "4"
    assert "RC2 required" in page.locator("#summary").inner_text()
    page.click("#clearPhrase")
    assert "RC2 required" not in page.locator("#summary").inner_text()
    page.click("#undo")
    page.click("#redo")
    page.click("#undo")
    page.locator("#presetName").fill("Round trip")
    page.click("#store")
    page.click("#recall")
    page.click("#compare")
    page.wait_for_function("!document.querySelector('#work').disabled", timeout=90000)
    assert page.locator("audio").count() == 2, page.locator("#report").inner_text()
    assert "Phrase on" in page.locator("#rollLabel").inner_text()
    assert page.locator("#score").is_visible()
    # Simulate a user starting each player. Switching should move the playhead.
    off, on = page.locator("audio").all()
    off.evaluate("a=>{a.currentTime=1;return a.play()}")
    on.evaluate("a=>a.play()")
    assert off.evaluate("a=>a.paused") and on.evaluate("a=>a.currentTime>=1")
    page.click("#bass")
    assert page.locator("#bank").input_value() == "13"
    assert "RC3 required" in page.locator("#summary").inner_text()
    page.click("#clearBass")
    assert "RC2 required" in page.locator("#summary").inner_text()
    page.click("#undo")
    page.click("#compareBass")
    page.wait_for_function("!document.querySelector('#work').disabled", timeout=90000)
    assert page.locator("audio").count() == 2
    score = page.locator("#rollLabel").inner_text()
    assert "Bass-Synth on" in score and "Bass notes" in score
    page.select_option("#bars", "1")
    page.select_option("#bounce", "7")
    page.click("#render")
    page.wait_for_function("!document.querySelector('#work').disabled", timeout=90000)
    assert page.locator("audio").count() == 6, page.locator("#report").inner_text()
    page.click("#notes")
    page.wait_for_function("!document.querySelector('#work').disabled", timeout=90000)
    with page.expect_download() as download:
        page.click("#tracks a")
    path = folder / (engine.name + ".mid")
    download.value.save_as(path)
    assert path.read_bytes()[:4] == b"MThd"
    page.set_viewport_size({"width": 375, "height": 812})
    assert page.evaluate("document.documentElement.scrollWidth") == 375
    assert not errors, errors
    print(engine.name, browser.version, "offline A/B, playhead, score, six stems, MIDI and mobile width passed", flush=True)
    browser.close()
    return path.read_bytes()


if __name__ == "__main__":
    with TemporaryDirectory() as tmp, sync_playwright() as p:
        chrome = check(p.chromium, Path(tmp))
        firefox = check(p.firefox, Path(tmp))
        assert chrome == firefox

#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the actual compressed FM-1 page offline with a local fixture."""
import gzip
import os
from pathlib import Path
import sys

from playwright.sync_api import sync_playwright

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "hub"))
from prepare import page_response

html = gzip.decompress(page_response().split(b"\r\n\r\n", 1)[1])
origin = "http://fm1.test/"


def serve(route):
    req = route.request
    if req.url == origin:
        route.fulfill(content_type="text/html", body=html)
    elif req.url in (origin + "poll", origin + "stop"):
        ok = req.headers.get("x-mdma") == "123456"
        route.fulfill(status=200 if ok else 403, body="000147F5" if ok else "")
    else:
        # A retired stream can redirect to an ordinary HTML page.
        route.fulfill(content_type="text/html", body="<title>Offline</title>")


with sync_playwright() as playwright:
    chrome = playwright.chromium.launch(executable_path=os.environ.get("CHROMIUM"))
    for mobile in (False, True):
        page = chrome.new_page(viewport={"width": 320 if mobile else 750, "height": 720},
                               has_touch=mobile)
        page.set_default_timeout(4000)
        errors = []
        page.on("pageerror", lambda error: errors.append(error))
        page.route("**/*", serve)
        page.goto(origin)
        assert page.get_by_role("link", name="MDMA source on GitHub").get_attribute("href") == "https://github.com/mdmarinato/MDMA"
        seen = set()
        for paired in (False, True):
            if paired:
                for code in ("000000", "123456"):
                    page.fill("#code", code)
                    page.click("#pair button")
                    if code == "000000":
                        page.get_by_text("OFFLINE", exact=True).wait_for()
                page.wait_for_selector("#library")
            for button in page.locator(".tip:visible").all():
                seen.add(button.get_attribute("aria-label"))
                if mobile:
                    button.tap()
                else:
                    button.hover()
                tip = page.locator("[role=tooltip]:visible")
                box = tip.bounding_box()
                assert box["x"] >= 0 and box["x"] + box["width"] <= page.viewport_size["width"]
                assert tip.get_attribute("id") == button.get_attribute("aria-describedby")
                page.keyboard.press("Escape")
                assert tip.count() == 0
            assert page.evaluate("document.documentElement.scrollWidth<=innerWidth")
        assert len(seen) == 8
        page.focus("#stations")
        page.keyboard.press("Shift+Tab")
        assert page.locator("[role=tooltip]:visible").count() == 1
        page.keyboard.press("Escape")
        page.select_option("#stations", index=3)
        page.click("#play")
        page.get_by_text("Full Radio is unavailable", exact=False).wait_for()
        assert page.locator("#library").is_visible() and not errors, errors
        page.close()
    chrome.close()
print("Radio source, eight help topics, pairing, unavailable stream and phone layout passed.")

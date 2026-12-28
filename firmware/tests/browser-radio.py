#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the actual compressed FM-1 page offline with a local fixture."""
import gzip
import json
import base64
import zlib
from io import BytesIO
import os
from pathlib import Path
import sys
from time import sleep
import wave

from playwright.sync_api import sync_playwright

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "hub"))
from prepare import page_response

html = gzip.decompress(page_response().split(b"\r\n\r\n", 1)[1])
origin = "http://fm1.test/"


def stereo_wav():
    data = BytesIO()
    with wave.open(data, "wb") as wav:
        wav.setparams((2, 2, 44100, 0, "NONE", ""))
        # Opposite polarity lets the test distinguish PCM from silence and mono.
        wav.writeframes((b"\x00\x20\x00\xe0" * 50 + b"\x00\xe0\x00\x20" * 50) * 882)
    return data.getvalue()


project = b"MGR7" + bytes(4068)
checksum = zlib.crc32(project)


def serve(route):
    req = route.request
    state = command + ("2FFA9" if mobile else "1FFA9")
    if req.url == "https://stream.nightride.fm/nightride.mp3" or (req.url == "https://one.test/" and remote["cmd"].startswith("P:")):
        route.fulfill(content_type="audio/wav", headers={"Access-Control-Allow-Origin": "*"}, body=stereo_wav())
    elif req.url == origin:
        route.fulfill(content_type="text/html", body=html)
    elif req.url in (origin + "wallpaper", origin + "saver-image"):
        assert req.headers.get("x-mdma") == "123456"
        target = req.url.rsplit("/",1)[1]
        payload = req.post_data_buffer or b""
        assert payload in (b"", bytes([224 if target=="wallpaper" else 28])*3600)
        images[target]=payload
        route.fulfill(status=200,body=state)
    elif req.url == origin + "search-results":
        assert req.headers.get("x-mdma") == "123456"
        data = req.post_data_buffer
        assert data[:2] == b"\x01\x00" and data[10:12] == b"\x02\x02"
        assert data[12:34].strip() == b"Flashback" and data[34:56].strip() == b"Flashback  2"
        remote["tab"] = data[2:10].decode()
        route.fulfill(status=200,body=state)
    elif req.url == origin + "snapshot":
        assert req.method == "POST" and req.headers.get("x-mdma") == "123456"
        route.fulfill(content_type="application/octet-stream", body=project + checksum.to_bytes(4, "little"))
    elif req.url.startswith("https://de1.api.radio-browser.info/"):
        route.fulfill(json=[{"name": "Flashback", "url_resolved": url} for url in
                            ("https://one.test/", "https://two.test/", "https://one.test/", "http://bad.test/")])
    elif req.url in (origin + "poll", origin + "stop", origin + "title", origin + "pcm"):
        ok = req.headers.get("x-mdma") == "123456"
        headers = {"X-MDMA-Search": remote["cmd"]} if ok and remote["cmd"] else {}
        if req.url.endswith("/pcm") and remote.get("slow"):
            sleep(.067) # Keep PCM continuously queued on the same request lane.
        route.fulfill(status=200 if ok else 403, body=state if ok else "",headers=headers)
    else:
        # A retired stream can redirect to an ordinary HTML page.
        route.fulfill(content_type="text/html", body="<title>Offline</title>")


with sync_playwright() as playwright:
    chrome = playwright.chromium.launch(executable_path=os.environ.get("CHROMIUM"))
    for mobile in (False, True):
        command = "000"
        images = {}
        remote = {"cmd": "", "tab": ""}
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
                assert page.locator("#skin").inner_text() == ("FRACTAL" if mobile else "PRISMA") + " / WI-FI"
                assert page.locator("body").evaluate("el=>el.classList.contains('fractal')") == mobile
                assert not page.locator("header svg").count()
                assert page.locator("header strong").evaluate("el=>getComputedStyle(el,'::before').content") == "none"
                for tool in ("City Designer", "Live Visual"):
                    link = page.get_by_role("link", name=tool, exact=True)
                    assert link.is_visible()
                    # Keep the embedded links pinned to previously published companions.
                    version = "1.2.8"
                    asset = f"MDMA-{tool.replace(' ', '-')}-{version}.html"
                    assert link.get_attribute("href") == (
                        f"https://github.com/mdmarinato/MDMA/releases/download/v{version}/{asset}")
                    manifest = Path(__file__).resolve().parents[2] / "downloads" / f"v{version}" / "SHA256SUMS-ALL.txt"
                    assert any(line.endswith("  " + asset) for line in manifest.read_text().splitlines())
                # The device issues OCT+ on its next status poll before any browser Play.
                with page.expect_request(lambda r: r.url == origin+"pcm" and any(r.post_data_buffer)):
                    command = "011"
                assert page.locator("#title").inner_text() == "Nightride"
                command = "024"
                page.get_by_text("Stopped on FM-1.", exact=True).wait_for()
                command = "030"
            logo = page.locator("header img").bounding_box()
            credit = page.get_by_text("by mdmarinato", exact=True).bounding_box()
            assert credit["x"] >= logo["x"] + logo["width"]
            assert logo["y"] <= credit["y"] < logo["y"] + logo["height"]
            assert "MAKE MUSIC. NOT PROJECTS." in page.locator("header").inner_text()
            for button in page.locator(".tip:visible").all():
                seen.add(button.get_attribute("aria-label"))
                if not mobile:
                    page.mouse.move(2, 2)
                button.evaluate("el => el.scrollIntoView({block:'center'})")
                page.evaluate("new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(() => resolve(true))))")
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
        assert len(seen) == 11
        wall = page.locator('[data-image="wallpaper"]')
        saver = page.locator('[data-image="saver-image"]')
        for box,color in ((wall,"red"),(saver,"lime")):
            image = page.evaluate("""color => {
              const c=document.createElement('canvas'),ctx=c.getContext('2d');
              ctx.fillStyle=color;ctx.fillRect(0,0,c.width,c.height);
              return c.toDataURL().split(',')[1];
            }""", color)
            box.locator("input").set_input_files({"name":color+".png","mimeType":"image/png","buffer":base64.b64decode(image)})
            box.get_by_text("Preview ready.", exact=True).wait_for()
            assert box.locator("canvas").is_visible()
            box.get_by_role("button",name="Send image").click()
            box.get_by_text("Sent. Select CUSTOM", exact=False).wait_for()
        assert images["wallpaper"] != images["saver-image"]
        assert page.evaluate("document.documentElement.scrollWidth<=innerWidth")
        wall.get_by_role("button",name="Clear image").click()
        wall.get_by_text("Custom image cleared.", exact=True).wait_for()
        assert not wall.locator("canvas").is_visible() and saver.locator("canvas").is_visible()
        assert images["wallpaper"]==b"" and images["saver-image"]==bytes([28])*3600
        assert wall.get_by_role("button",name="Send image").is_disabled()
        wall.locator("input").set_input_files({"name":"broken.png","mimeType":"image/png","buffer":b"bad"})
        wall.get_by_text("Choose a supported photo", exact=False).wait_for()
        assert wall.get_by_role("button",name="Send image").is_disabled()
        with page.expect_download() as backup:
            page.click("#snapshot")
        assert backup.value.suggested_filename == "MDMA-cities.json"
        assert json.loads(backup.value.path().read_text()) == {
            "format": "mdma-native-mgr7", "bytes": 4072, "crc32": checksum,
            "data": base64.b64encode(project).decode("ascii")}
        assert page.evaluate("""() => {
          try {cityFile(new ArrayBuffer(4076))} catch {return true}
          return false
        }""")
        page.locator("#stations").evaluate("el => el.scrollIntoView({block: 'center'})")
        page.evaluate("new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(() => resolve(true))))")
        page.focus("#stations")
        page.keyboard.press("Shift+Tab")
        assert page.locator("[role=tooltip]:visible").count() == 1
        page.keyboard.press("Escape")
        assert page.locator("#stations option").all_text_contents() == ["Nightride", "FIP", "FIP Electro", "FIP Jazz", "FIP Groove", "Chillsynth", "RMF FM", "Datawave"]
        assert "Full Radio" not in page.content()
        remote["slow"] = True
        with page.expect_request(lambda r: r.url == origin+"pcm" and any(r.post_data_buffer)):
            page.click("#play")
        with page.expect_request(lambda r: r.url == origin+"search-results"):
            remote["cmd"] = "S:0001:Flashback"
        assert page.locator("#title").inner_text() == "Nightride"
        remote["slow"] = False
        assert page.locator("#stations option").filter(has_text="Flashback").count() == 2
        remote["cmd"] = "P:0001:" + remote["tab"] + ":0"
        page.wait_for_function("document.querySelector('#title').textContent === 'Flashback'")
        with page.expect_request(lambda r: r.url == origin+"pcm" and any(r.post_data_buffer)):
            page.wait_for_function("document.querySelector('#status').textContent.startsWith('Sending audio')")
        remote["cmd"] = ""
        page.click("#stop")

        page.fill("#query", "Flashback")
        for _ in range(2):
            with page.expect_response(lambda r: "radio-browser.info" in r.url):
                page.click("#search button")
            page.get_by_text("2 results.", exact=False).wait_for()
            labels = page.locator("#stations option").all_text_contents()
            assert labels[8:] == ["Flashback", "Flashback · 2"], labels
        page.select_option("#stations", label="Flashback · 2")
        page.click("#favorite")
        assert page.locator("#favorite").inner_text() == "★ Remove"
        page.reload()
        page.fill("#code", "123456")
        page.click("#pair button")
        page.select_option("#favorites", label="Flashback · 2")
        assert page.locator("#stations").input_value() == "https://two.test/"
        assert page.locator("#stations option").all_text_contents()[:8] == ["Nightride", "FIP", "FIP Electro", "FIP Jazz", "FIP Groove", "Chillsynth", "RMF FM", "Datawave"]
        page.click("#favorite")
        assert page.locator("#favorites").is_disabled()
        page.select_option("#stations", label="FIP Electro")
        page.click("#play")
        page.get_by_text("Retrying in 1s", exact=False).wait_for()
        page.click("#stop")
        page.wait_for_timeout(1150)
        assert page.locator("#status").inner_text() == "Stopped."
        if not mobile:
            attempts = []
            page.on("request", lambda req: attempts.append(req.url) if "fipelectro-midfi" in req.url else None)
            page.click("#play")
            page.get_by_text("Source unavailable. Try another station or a local file.", exact=True).wait_for(timeout=12000)
            assert len(attempts) == 4, attempts

            # Recover from one failed request with no user action or new pairing.
            responses = [b"unavailable", stereo_wav()]
            def recover(route):
                route.fulfill(content_type="audio/wav", headers={"Access-Control-Allow-Origin": "*"},
                              body=responses.pop(0))
            page.route("https://one.test/", recover)
            page.fill("#query", "Flashback")
            page.click("#search button")
            page.select_option("#stations", label="Flashback")
            with page.expect_request(lambda r: r.url == origin + "pcm" and any(r.post_data_buffer)):
                page.click("#play")
            assert not responses
            page.click("#stop")
            page.select_option("#stations", label="FIP Electro")
        page.click("#play")
        page.get_by_text("Source unavailable", exact=False).wait_for()
        page.set_input_files("#file", {"name": "stereo.wav", "mimeType": "audio/wav", "buffer": stereo_wav()})
        with page.expect_request(lambda r: r.url == origin + "pcm" and any(r.post_data_buffer)) as audio:
            page.click("#play")
        block = audio.value.post_data_buffer
        assert len(block) == 8192
        samples = memoryview(block).cast("h")
        assert any(l > 7000 and r < -7000 for l, r in zip(samples[::2], samples[1::2]))
        assert page.locator("#title").inner_text() == "stereo.wav"
        command = "04P"
        page.get_by_text("Paused on FM-1.", exact=True).wait_for()
        stopped_pcm = []
        page.on("request", lambda req: stopped_pcm.append(req.url) if req.url == origin+"pcm" else None)
        page.wait_for_timeout(400)
        assert not stopped_pcm, stopped_pcm
        assert page.locator("#title").inner_text() == "stereo.wav"
        with page.expect_request(lambda r: r.url == origin+"pcm" and any(r.post_data_buffer)):
            command = "05R"
        assert page.locator("#title").inner_text() == "stereo.wav"
        with page.expect_request(origin + "stop"):
            page.click("#stop")
        page.get_by_text("Stopped.", exact=True).wait_for()
        assert page.locator("#library").is_visible() and not errors, errors
        page.close()
    chrome.close()
print("Radio pairing, first OCT+ playback, remote stop, tool downloads, help, search, favorites, bounded retry, unavailable stream, stereo PCM, stop and responsive layout passed.")

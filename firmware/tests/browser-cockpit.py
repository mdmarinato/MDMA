#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Real localhost Chromium smoke for the shared cockpit; no real USB/audio.

Run with Playwright's Chromium installed, or set CHROMIUM to a compatible
local executable. This checks browser behavior, not physical FM-1 timing.
"""
import base64
import json
import os
import shutil
import struct
import subprocess
import tempfile
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from threading import Thread

from playwright.sync_api import sync_playwright


ROOT = Path(__file__).resolve().parents[2] / "docs"


class Quiet(SimpleHTTPRequestHandler):
    def log_message(self, *_):
        pass


def downloaded(page, locator, folder):
    with page.expect_download() as event:
        locator.click()
    take = event.value
    path = Path(folder) / take.suggested_filename
    take.save_as(path)
    assert path.stat().st_size > 64, f"Empty download: {path.name}"
    return path


def png_info(path):
    prefix = path.read_bytes()[:29]
    assert prefix[:8] == b"\x89PNG\r\n\x1a\n" and prefix[12:16] == b"IHDR"
    return (*struct.unpack(">II", prefix[16:24]), prefix[25])


def png_alpha(page, path):
    # Inspect pixels of the actual downloaded artifact, not the possibly
    # unpainted underlying source canvas. No external network request.
    encoded = base64.b64encode(path.read_bytes()).decode("ascii")
    return page.evaluate("""async encoded => {
        const bytes=Uint8Array.from(atob(encoded),c=>c.charCodeAt(0));
        const bitmap=await createImageBitmap(new Blob([bytes],{type:'image/png'}));
        const canvas=document.createElement('canvas');canvas.width=bitmap.width;canvas.height=bitmap.height;
        const ctx=canvas.getContext('2d',{alpha:true});ctx.drawImage(bitmap,0,0);bitmap.close();
        const d=ctx.getImageData(0,0,canvas.width,canvas.height).data;
        let min=255,max=0;for(let i=3;i<d.length;i+=4){min=Math.min(min,d[i]);max=Math.max(max,d[i]);}
        return [min,max];
    }""", encoded)


def check_source_loss(child):
    # Replace both permission APIs before clicking any input control.
    # No real microphone, device, output or Web MIDI permission is used.
    child.evaluate("""() => {
        const input=Object.assign(new EventTarget(),{
            type:'input', state:'connected', name:'Test MIDI', id:'mock',
            async open(){}, async close(){this.closed=true;}
        });
        const access={inputs:new Map([[input.id,input]])};
        Object.defineProperty(navigator,'requestMIDIAccess',{value:async ()=>access});
        Object.defineProperty(navigator,'mediaDevices',{value:{
            getUserMedia:()=>new Promise((_,reject)=>{window.rejectAudio=reject;})
        }});
        window.dropMidi=()=>{input.state='disconnected';access.onstatechange();};
        window.midiClosed=()=>input.closed;
        document.getElementById('midi-permission').click();
    }""")
    child.wait_for_function("!document.getElementById('midi-port').disabled")
    child.locator("#midi-port").select_option("mock")
    child.evaluate("document.getElementById('midi-connect').click()")
    child.wait_for_function("!document.getElementById('midi-disconnect').disabled")
    child.evaluate("document.getElementById('start').click()")
    assert child.locator("#record").is_disabled(), "Cannot record during a pending source change"
    child.evaluate("window.rejectAudio(Error('Synthetic denial'))")
    child.wait_for_function("!document.getElementById('record').disabled")
    # Keep a second, unused source open. Loss of the selected source must
    # end this take without silently switching to the synthetic waveform.
    child.evaluate("document.getElementById('demo').click()")
    child.locator("#signal-mode").select_option("midi")
    child.evaluate("document.getElementById('record').click()")
    child.wait_for_function("!document.getElementById('finish').disabled")
    child.wait_for_timeout(800)
    child.evaluate("window.dropMidi()")
    child.wait_for_function("window.midiClosed() && document.getElementById('finish').disabled")
    assert child.locator("#signal-mode").input_value() == "midi"
    assert child.locator("#record").is_disabled()
    assert "MIDI input disconnected" in child.locator("#status").inner_text()
    assert child.locator('#files a[download$=".webm"]').count() == 1
    assert child.locator('#files a[download$=".json"]').count() == 0
    child.evaluate("document.getElementById('clear-files').click()")
    child.evaluate("document.getElementById('stop').click()")
    print("Pending source guard, simulated MIDI loss, take finalization without source substitution PASS")


def check_audio_opt_in(page, child, downloads):
    # A zero-valued Web Audio graph terminates at a MediaStream, never a
    # speaker or microphone. Inspect the real MediaRecorder's input tracks.
    child.evaluate("""async () => {
        const ctx=window.syntheticAudio=new AudioContext();
        await ctx.resume();
        const silent=ctx.createConstantSource(), target=ctx.createMediaStreamDestination();
        silent.offset.value=0;silent.connect(target);silent.start();
        navigator.mediaDevices.getUserMedia=async ()=>target.stream;
        navigator.mediaDevices.enumerateDevices=async ()=>[];
        window.MediaRecorder=class extends window.MediaRecorder {
            constructor(stream, options){
                super(stream,options);
                window.audioTracks=this.stream.getAudioTracks().length;
            }
        };
        document.getElementById('start').click();
    }""")
    child.wait_for_function("!document.getElementById('include-audio').disabled")
    include = child.locator("#include-audio")
    assert not include.is_checked()
    include.check()
    child.locator("#signal-mode").select_option("midi")
    assert include.is_disabled() and not include.is_checked()
    child.locator("#signal-mode").select_option("audio")
    for opt_in in (False, True):
        assert not include.is_checked()
        if opt_in:
            include.check()
        child.evaluate("document.getElementById('record').click()")
        child.wait_for_function("!document.getElementById('finish').disabled")
        assert include.is_disabled() and child.evaluate("window.audioTracks") == int(opt_in)
        child.wait_for_timeout(1100)
        child.evaluate("document.getElementById('finish').click()")
        child.wait_for_function("document.getElementById('finish').disabled")
        assert not include.is_checked()
        take = downloaded(page, child.locator('#files a[download$=".webm"]'), downloads)
        if ffprobe := shutil.which("ffprobe"):
            result = json.loads(subprocess.check_output([ffprobe, "-v", "error", "-show_streams", "-of", "json", str(take)]))
            expected = ["audio", "video"] if opt_in else ["video"]
            assert sorted(s["codec_type"] for s in result["streams"]) == expected
        child.evaluate("document.getElementById('clear-files').click()")
    child.evaluate("document.getElementById('stop').click()")
    child.evaluate("window.syntheticAudio.close()")
    assert include.is_disabled() and not include.is_checked()
    print("Silent Web Audio waveform, explicit per-take audio track opt-in and reset PASS")


def main():
    server = ThreadingHTTPServer(("127.0.0.1", 0), partial(Quiet, directory=ROOT))
    Thread(target=server.serve_forever, daemon=True).start()
    origin = f"http://127.0.0.1:{server.server_port}"
    try:
        with sync_playwright() as p, tempfile.TemporaryDirectory() as downloads:
            executable = os.environ.get("CHROMIUM")
            # Exercise a visible-source workflow in CI without Chromium's
            # background-occlusion throttling; this is not a production
            # guarantee for hidden tabs or physical timing.
            options = {"headless": True, "args": [
                "--disable-background-timer-throttling",
                "--disable-renderer-backgrounding",
                "--disable-backgrounding-occluded-windows",
            ]}
            if executable:
                options["executable_path"] = executable
            browser = p.chromium.launch(**options)
            context = browser.new_context(accept_downloads=True, viewport={"width": 1280, "height": 900})
            # Never fetch any station, asset or external page.
            context.route("**/*", lambda route: route.continue_() if (route.request.url.startswith(origin + "/") or route.request.url.startswith("blob:" + origin + "/")) else route.abort())
            page = context.new_page()
            errors = []
            page.on("pageerror", lambda error: errors.append(str(error)))
            page.on("dialog", lambda dialog: dialog.accept())
            page.goto(origin + "/performance-cockpit.html")
            assert page.locator("#tool-frame-host iframe").count() == 0

            page.locator('[data-tool="live"]').focus()
            page.keyboard.press("ArrowRight")
            assert page.evaluate("document.activeElement.dataset.tool") == "mask"
            assert page.locator("#tool-frame-host iframe").count() == 0
            page.keyboard.press("ArrowLeft")
            assert page.evaluate("document.activeElement.dataset.tool") == "live"
            page.keyboard.press("Enter")
            live = page.frame_locator("#tool-frame-host iframe")
            live.locator("#display").wait_for()
            page.wait_for_function("document.getElementById('capture-source').textContent==='FM-1 LCD'")
            assert page.evaluate("document.activeElement.id") == "capture-source"
            assert live.locator("#full").is_hidden()
            assert live.locator("#record").is_visible()
            with page.expect_popup() as event:
                page.locator("#capture-project").click()
            popup = event.value
            popup.on("pageerror", lambda error: errors.append(str(error)))
            popup.locator("canvas").wait_for()
            popup.wait_for_function("document.querySelector('canvas').width===720")
            assert popup.locator("canvas").evaluate("(c)=>getComputedStyle(c).imageRendering") == "pixelated"
            page.locator("#capture-png").click()
            lcd_link = page.locator("#capture-files a").first
            lcd_link.wait_for()
            lcd_file = downloaded(page, lcd_link, downloads)
            assert png_info(lcd_file)[:2] == (720, 720)
            assert png_alpha(page, lcd_file) == [255, 255], "Shared LCD PNG must be opaque even before device paint"

            page.locator('[data-tool="mask"]').click()
            mask = page.frame_locator("#tool-frame-host iframe")
            mask.locator("#midi-demo").wait_for()
            assert page.locator("#tool-frame-host iframe").count() == 1
            page.wait_for_function("document.getElementById('capture-source').textContent==='Psychedelic mask'")
            for duplicate in ("#project", "#full", "#snapshot"):
                assert mask.locator(duplicate).is_hidden()
            assert mask.locator("#record").is_visible()
            mask.locator("#midi-demo").click()
            mask.locator("#matte").select_option("key")
            popup.wait_for_function("document.querySelector('canvas').width===1280")
            popup.wait_for_function("""() => {
                const c=document.querySelector('canvas'),p=c.getContext('2d').getImageData(0,0,1,1).data;
                return p[0]===0&&p[1]===255&&p[2]===0&&p[3]===255;
            }""")
            child = next(f for f in page.frames if f.url.endswith("/visual-mask.html"))
            child.wait_for_function("""() => {
                const c=document.querySelector('#mask'),d=c.getContext('2d').getImageData(0,0,c.width,c.height).data;
                let empty=false,ink=false;
                for(let i=3;i<d.length;i+=4){empty ||= d[i]===0;ink ||= d[i]>0;if(empty&&ink)return true;}
                return false;
            }""")
            page.locator("#capture-png").click()
            mask_link = page.locator("#capture-files a").nth(1)
            mask_link.wait_for()
            mask_file = downloaded(page, mask_link, downloads)
            assert png_info(mask_file) == (1280, 720, 6), "Mask snapshot must retain RGBA"
            low, high = png_alpha(page, mask_file)
            assert low == 0 and high > 0, "Downloaded mask PNG must contain transparent and visible pixels"

            # No real microphone or MIDI access; the synthetic signal fixture
            # drives a video-only take through the native mask recorder.
            if mask.locator("#record").is_enabled():
                assert mask.locator("#mark").is_disabled()
                mask.locator("#record").click()
                child.wait_for_function("!document.getElementById('finish').disabled")
                mask.locator("#mark").click()
                assert "Cue 1 at " in mask.locator("#cue-status").inner_text()
                page.wait_for_timeout(1200)
                mask.locator("#mark").press("Control+Shift+M")
                mask.locator("#mark").press("Shift+M")
                assert "Cue 2 at " in mask.locator("#cue-status").inner_text()
                mask.locator("#finish").click()
                assert mask.locator("#mark").is_disabled()
                webm_link = mask.locator("#files a").first
                webm_link.wait_for()
                take = downloaded(page, webm_link, downloads)
                assert take.read_bytes()[:4] == b"\x1a\x45\xdf\xa3", "Missing WebM/EBML header"
                sidecar = downloaded(page, mask.locator('#files a[download$=".json"]'), downloads)
                assert sidecar.stem == take.stem
                log = json.loads(sidecar.read_text())
                assert log["clock"] == "browser elapsed" and log["timebase"] == "ms"
                assert log["audio"] is False
                first, second = log["events"]
                assert [first["detail"], second["detail"]] == ["Cue 1", "Cue 2"]
                assert all(e["type"] == "marker" for e in log["events"])
                assert first["ms"] >= 0 and second["ms"] - first["ms"] >= 1000
                mask.locator("#clear-files").click()
                assert mask.locator("#files a").count() == 0
                ffprobe = shutil.which("ffprobe")
                if ffprobe:
                    result = json.loads(subprocess.check_output([ffprobe, "-v", "error", "-show_streams", "-of", "json", str(take)]))
                    assert [(s["codec_type"], s.get("width"), s.get("height")) for s in result["streams"]] == [("video", 1280, 720)]
                print("Native opaque WebM smoke PASS (synthetic signals, video-only, keyboard and button JSON cues)")
            else:
                print("Native WebM smoke unavailable in this browser; no recording claim")

            page.locator('[data-tool="city"]').click()
            assert "Disconnect MIDI" in page.locator("#tool-status").inner_text()
            could_record = mask.locator("#record").is_enabled()
            mask.locator("#midi-stop").click()
            if could_record:
                check_source_loss(child)
                check_audio_opt_in(page, child, downloads)
            page.locator('[data-tool="city"]').click()
            city = page.frame_locator("#tool-frame-host iframe")
            city.locator("#work").wait_for()
            assert page.locator("#tool-frame-host iframe").count() == 1
            popup.wait_for_function("""() => {
                const p=document.querySelector('canvas').getContext('2d').getImageData(0,0,1,1).data;
                return p[0]===0&&p[1]===0&&p[2]===0&&p[3]===255;
            }""")
            with popup.expect_event("close"):
                page.locator("#capture-close").click()
            assert popup.is_closed()
            assert page.evaluate("document.activeElement.dataset.tool") == "mask"
            page.locator("#tool-close").click()
            assert page.evaluate("document.activeElement.dataset.tool") == "city"
            page.locator("#capture-clear").click()
            assert page.locator("#capture-workspace").is_hidden()
            assert page.locator("#tool-frame-host iframe").count() == 0
            page.set_viewport_size({"width": 390, "height": 844})
            assert page.evaluate("document.documentElement.scrollWidth <= innerWidth + 1")
            assert not errors, errors
            browser.close()
            print("Browser cockpit smoke PASS: one tool/popup, source switch, alpha PNG, opaque matte, keyboard/focus, guard, cleanup, narrow viewport")
    finally:
        server.shutdown()


if __name__ == "__main__":
    main()

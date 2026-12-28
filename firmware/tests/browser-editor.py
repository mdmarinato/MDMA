#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check the standalone editor without a server, network or MIDI device."""
import io
import json
import struct
import wave
from zipfile import ZipFile
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from playwright.sync_api import sync_playwright

EDITOR = Path(__file__).resolve().parents[2] / "docs" / "backup.html"


def check_port_selection(browser, url):
    page = browser.new_page()
    try:
        page.route("**/*", lambda route: route.abort())
        page.route(url, lambda route: route.fulfill(path=EDITOR, content_type="text/html"))
        page.goto(url)
        page.evaluate("""() => {
          const port = (id,name) => ({id,name,state:'connected'});
          window.otherPorts = {
            inputs:new Map([['other-in',port('other-in','Other keyboard')]]),
            outputs:new Map([['other-out',port('other-out','Other synth')]])
          };
          Object.defineProperty(navigator,'requestMIDIAccess',{value:async()=>otherPorts});
        }""")
        page.click("#connect")
        page.wait_for_function("typeof otherPorts.onstatechange==='function'")
        assert page.input_value("#input") == page.input_value("#output") == ""
        assert page.is_disabled("#save") and page.is_disabled("#restore")
        page.evaluate("""() => {
          otherPorts.inputs.set('fm-in',{id:'fm-in',name:'FM-1',state:'connected'});
          otherPorts.outputs.set('fm-out',{id:'fm-out',name:'FM-1',state:'connected'});
          otherPorts.onstatechange();
        }""")
        page.select_option("#input", "fm-in")
        page.select_option("#output", "fm-out")
        assert page.is_enabled("#restore")
        page.evaluate("otherPorts.outputs.delete('fm-out'); otherPorts.onstatechange()")
        assert page.input_value("#input") == "fm-in"
        assert page.input_value("#output") == ""
        assert page.is_disabled("#save") and page.is_disabled("#restore")
        page.evaluate("otherPorts.onstatechange()")
        assert page.input_value("#output") == "", "Later port events must not silently replace a lost route"
        page.select_option("#output", "other-out")
        assert page.is_enabled("#restore"), "An explicitly selected virtual bridge is still allowed"
    finally:
        page.close()


def check_backup_sources(page, folder):
    # A device with an old flash save, a different RAM project and no
    # connection to the editor's local working copy. Exercise real MIDI framing.
    page.evaluate("""() => {
      const input = Object.assign(new EventTarget(),{id:'in',name:'FM-1'});
      const flash=fresh(), ram=upgrade(fresh());
      row(flash)[0]=112;row(ram)[0]=156;
      window.device={flash:encode(flash),ram:encode(ram),ops:[]};
      let snapshot;
      const output={id:'out',name:'FM-1',send(request){
        const op=request[6],at=op===2?request[7]+(request[8]<<7):0;
        device.ops.push(op);
        const reply=[240,...prefix,op,0,at&127,at>>7];
        if(op===7&&device.reject)reply[7]=1;
        else if(op===1||op===7){
          snapshot=wireBytes(op===7?flash:ram);
          reply.push(snapshot.length&127,snapshot.length>>7,...digits(crc32(snapshot)));
        }else if(op===2){
          for(const v of snapshot.slice(at,at+64))reply.push(v&127,v>>7);
          if(device.corrupt&&at===0)reply[10]^=1;
        }else throw Error('Unexpected MIDI write');
        const event=new Event('midimessage');
        event.data=Uint8Array.from([...reply,247]);
        queueMicrotask(()=>input.dispatchEvent(event));
      }};
      midi={inputs:new Map([['in',input]]),outputs:new Map([['out',output]])};ports(true);
    }""")
    before = page.evaluate("Array.from(bytes)")
    for button, source, op in [("lastSave", "flash", 7), ("save", "ram", 1)]:
        page.evaluate("device.ops=[]")
        with page.expect_download() as download:
            page.click("#" + button)
        path = folder / (source + ".json")
        download.value.save_as(path)
        assert json.loads(path.read_bytes()) == page.evaluate("device." + source)
        assert page.evaluate("device.ops") == [op] + [2] * 64
    page.evaluate("device.ops=[];device.reject=true")
    page.click("#lastSave")
    assert "valid save" in page.inner_text("#progress")
    assert page.evaluate("device.ops") == [7]
    page.evaluate("device.reject=false;device.corrupt=true")
    page.click("#lastSave")
    assert "Invalid device checksum" in page.inner_text("#progress")
    assert page.evaluate("Array.from(bytes)") == before

    # Explicit conversion can be undone without re-encoding the old file.
    page.set_input_files("#file", folder / "flash.json")
    page.wait_for_selector("#upgrade")
    assert page.evaluate("encode(bytes)") == page.evaluate("device.flash")
    page.click("#upgrade")
    assert page.evaluate("encode(bytes).format") == "mdma-native-mgr7"
    page.click("#undo")
    assert page.evaluate("encode(bytes)") == page.evaluate("device.flash")
    page.once("dialog", lambda dialog: dialog.accept())
    page.click("#fresh")
    assert page.evaluate("Array.from(bytes)") == before


def check_library_selection(page):
    # A redraw must not silently change what the Load button would restore.
    control = page.locator("#controls input").first
    initial = control.input_value()
    page.fill("#presetName", "Alpha")
    page.click("#store")
    control.press("ArrowRight" if int(initial) < 20 else "ArrowLeft")
    stored = control.input_value()
    assert stored != initial
    page.fill("#presetName", "Zeta")
    page.click("#store")
    assert page.locator("#library option:checked").inner_text() == "Zeta"
    page.locator("#bpm").press("ArrowUp")
    page.locator("#bpm").press("Tab")
    assert page.locator("#library option:checked").inner_text() == "Zeta"
    control.press("ArrowLeft" if int(stored) > -20 else "ArrowRight")
    assert control.input_value() != stored
    page.click("#recall")
    assert control.input_value() == stored
    page.once("dialog", lambda dialog: dialog.accept())
    page.click("#forget")
    assert page.locator("#library option:checked").inner_text() == "Alpha"
    page.select_option("#scope", index=1)
    assert page.is_disabled("#recall")
    page.select_option("#scope", index=0)
    assert page.locator("#library option:checked").inner_text() == "Alpha"
    page.once("dialog", lambda dialog: dialog.accept())
    page.click("#forget")
    page.once("dialog", lambda dialog: dialog.accept())
    page.click("#fresh")


def check_grid(page):
    before = page.evaluate("Array.from(bytes)")
    first = page.get_by_role("button", name="Kick step 1", exact=True)
    last = page.get_by_role("button", name="Hat step 16", exact=True)
    for width in (320, 375):
        page.set_viewport_size({"width": width, "height": 812})
        first.focus()
        page.keyboard.press("ArrowRight")
        assert page.evaluate("document.activeElement.getAttribute('aria-label')") == "Kick step 2"
        page.keyboard.press("ArrowLeft")
        assert first.evaluate("b => b === document.activeElement")
        page.keyboard.press("End")
        page.keyboard.press("ArrowDown")
        assert last.evaluate("b => b === document.activeElement")
        assert page.locator("#grid").evaluate("""grid => {
            const bounds = grid.getBoundingClientRect();
            const label = grid.querySelector('span').getBoundingClientRect();
            const step = document.activeElement.getBoundingClientRect();
            return grid.scrollLeft > 0 && label.left >= bounds.left &&
                step.left >= label.right && step.right <= bounds.right + 1;
        }""")
        page.keyboard.press("ArrowUp")
        page.keyboard.press("Home")
        assert first.evaluate("b => b === document.activeElement")
        assert page.locator("#grid").evaluate("grid => grid.scrollLeft === 0")
    assert page.evaluate("Array.from(bytes)") == before
    page.set_viewport_size({"width": 1200, "height": 860})


def check_patterns(page):
    page.click('#tabs [value="1"]')
    for i, note in enumerate(("56", "-2", "-1")):
        page.locator("#steps select").nth(i).select_option(note)
    page.click("#copy")
    assert page.is_disabled("#paste")
    page.click('#tabs [value="4"]')
    assert page.is_disabled("#paste") and page.is_disabled("#copy")
    page.click('#tabs [value="0"]')
    assert page.is_disabled("#paste")
    page.select_option("#city", "1")
    page.click('#tabs [value="3"]')
    assert "3 melodic steps" in page.inner_text("#pastePlan")
    before = page.evaluate("Array.from(bytes)")
    page.click("#listenPaste")
    page.wait_for_function("!document.querySelector('#work').disabled", timeout=90000)
    a, b = page.locator("#audition audio").all()
    checksums = page.locator("#audition audio").evaluate_all(
        "players=>Promise.all(players.map(async p=>crc32(new Uint8Array(await (await fetch(p.src)).arrayBuffer()))))"
    )
    assert checksums[0] != checksums[1]
    a.evaluate("a=>{a.currentTime=0.5;return a.play()}")
    b.evaluate("a=>a.play()")
    assert a.evaluate("a=>a.paused") and b.evaluate("a=>a.currentTime>=0.5")
    assert page.evaluate("Array.from(bytes)") == before
    page.click("#paste")
    assert page.locator("#audition audio").count() == 0
    assert page.evaluate("readPattern(bytes,3)[0]") == [56, -2, -1] + [0] * 13
    page.click("#undo")
    assert page.evaluate("Array.from(bytes)") == before
    page.click("#redo")
    page.click("#left")
    assert page.evaluate("readPattern(bytes,3)[0]") == [-2, -1] + [0] * 13 + [56]
    page.click("#right")
    assert page.evaluate("readPattern(bytes,3)[0]") == [56, -2, -1] + [0] * 13
    page.click('#tabs [value="0"]')
    page.click("#copy")
    hits = page.evaluate("readPattern(bytes,0)")
    page.click("#right")
    assert page.evaluate("readPattern(bytes,0)") == [[line[-1], *line[:-1]] for line in hits]
    page.click("#paste")
    assert page.evaluate("readPattern(bytes,0)") == hits
    page.set_viewport_size({"width": 375, "height": 812})
    assert page.evaluate("document.documentElement.scrollWidth") == 375
    page.set_viewport_size({"width": 1200, "height": 860})
    page.once("dialog", lambda dialog: dialog.accept())
    page.click("#fresh")
    assert page.is_hidden("#upgrade") and page.is_disabled("#undo")


def check_backing(page, folder):
    def render(source):
        page.select_option("#bounce", str(source))
        page.click("#render")
        page.wait_for_function("!document.querySelector('#work').disabled", timeout=90000)

    def save_link(selector):
        with page.expect_download() as download:
            page.click(selector)
        return download.value.path().read_bytes()

    def read_pcm(data):
        with wave.open(io.BytesIO(data), "rb") as wav:
            assert (wav.getnchannels(), wav.getframerate(), wav.getsampwidth()) == (2, 44100, 2)
            return wav.readframes(wav.getnframes())

    before = page.evaluate("Array.from(bytes)")
    with ZipFile(io.BytesIO(save_link("#tracks .archive"))) as archive:
        assert len(archive.namelist()) == 6 and archive.testzip() is None
        stems = {name: archive.read(name) for name in archive.namelist()}
    path = folder / "tiny-test.wav"
    with wave.open(str(path), "wb") as wav:
        wav.setparams((1, 2, 44100, 441, "NONE", ""))
        wav.writeframes(struct.pack("<h", 2000) * 441)
    page.set_input_files("#wav", str(path))
    page.wait_for_selector("#clipControls")
    page.set_input_files("#wav", dict(name="bad.wav", mimeType="audio/wav", buffer=b"bad"))
    page.wait_for_function("document.querySelector('#clipMessage').textContent.startsWith('Choose')")
    assert "tiny-test.wav" in page.inner_text("#clipInfo")
    render(8)
    pcm = read_pcm(save_link("#tracks a"))
    assert pcm[:441*4] == struct.pack("<hh", 1000, 1000) * 441 and not any(pcm[441*4:])
    page.select_option("#clipMode", "Loop")
    page.fill("#clipGain", "25")
    render(7)
    with ZipFile(io.BytesIO(save_link("#tracks .archive"))) as archive:
        assert len(archive.namelist()) == 7 and archive.testzip() is None
        for name, data in stems.items():
            assert archive.read(name) == data
        clip = read_pcm(archive.read(next(n for n in archive.namelist() if "-Backing-" in n)))
        assert clip == struct.pack("<hh", 500, 500) * (len(pcm)//4)
    render(0)
    mixed = read_pcm(save_link("#tracks a"))
    page.set_viewport_size({"width": 320, "height": 812})
    assert page.evaluate("document.documentElement.scrollWidth") == 320
    page.click("#removeClip")
    render(0)
    dry = read_pcm(save_link("#tracks a"))
    assert len(mixed) == len(dry) == len(clip)
    assert struct.unpack_from("<h", mixed)[0] == struct.unpack_from("<h", dry)[0] + 500
    assert page.evaluate("Array.from(bytes)") == before


def check(engine, folder):
    options = {"executable_path": os.environ["CHROMIUM"]} if engine.name == "chromium" and os.getenv("CHROMIUM") else {}
    browser = engine.launch(headless=True, **options)
    page = browser.new_page(viewport={"width": 1200, "height": 860})
    errors = []
    page.on("pageerror", lambda err: errors.append(str(err)))
    url = "http://127.0.0.1/backup.html"
    page.route("**/*", lambda route: route.abort())
    page.route(url, lambda route: route.fulfill(path=EDITOR, content_type="text/html"))
    check_port_selection(browser, url)
    page.goto(url)
    page.context.set_offline(True)
    assert page.is_hidden("#upgrade") and "64 shared" in page.inner_text("#summary")
    assert page.title() == "MDMA · City Designer"
    assert page.locator("header small").inner_text() == "M-VAVE FM-1"
    check_grid(page)
    check_backup_sources(page, folder)
    check_library_selection(page)
    check_patterns(page)
    page.click("#add")
    assert "bytes" in page.inner_text("#capacity")
    page.select_option("#bank", "7")
    page.locator("#macros input").nth(0).fill("5")
    page.locator("#macros input").nth(1).fill("16")
    page.click("#euclid")
    assert page.locator("#grid div").first.locator("[aria-pressed=true]").count() == 5
    page.click("#phrase")
    assert page.locator("#bank").input_value() == "12"
    assert page.locator("#bars").input_value() == "4"
    assert "Phrase settings included" in page.locator("#summary").inner_text()
    page.click("#clearPhrase")
    assert "Phrase settings included" not in page.locator("#summary").inner_text()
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
    assert "Phrase off" in page.inner_text("#rollLabel")
    on.evaluate("a=>a.play()")
    assert "Phrase on" in page.inner_text("#rollLabel")
    assert off.evaluate("a=>a.paused") and on.evaluate("a=>a.currentTime>=1")
    page.click("#bass")
    assert page.locator("#bank").input_value() == "13"
    assert "Bass settings included" in page.locator("#summary").inner_text()
    page.click("#clearBass")
    assert "Phrase settings included" in page.locator("#summary").inner_text()
    page.click("#undo")
    page.click("#compareBass")
    page.wait_for_function("!document.querySelector('#work').disabled", timeout=90000)
    assert page.locator("audio").count() == 2
    score = page.locator("#rollLabel").inner_text()
    assert "Bass-Synth on" in score and "Bass notes" in score
    assert "14 · Bass / Synth" in page.inner_text("#bank option:checked")
    assert "K4 · Lead triangle" in page.inner_text("#macros")
    before = page.evaluate("Array.from(bytes)")
    page.click("#compareBoth")
    page.wait_for_function("!document.querySelector('#work').disabled", timeout=90000)
    assert "Both on" in page.inner_text("#rollLabel")
    assert "Playback matched" in page.inner_text("#report")
    assert page.evaluate("Array.from(bytes)") == before
    volumes = page.locator("audio").evaluate_all("players=>players.map(p=>p.volume)")
    assert len(volumes) == 2 and max(volumes) == 1 and 0 < min(volumes) < 1
    page.select_option("#sceneA", "2")
    assert page.is_disabled("#compareScenes")
    page.select_option("#sceneA", "1")
    page.uncheck("#match")
    page.click("#compareScenes")
    page.wait_for_function("!document.querySelector('#work').disabled", timeout=90000)
    assert page.evaluate("Array.from(bytes)") == before
    a, b = page.locator("audio").all()
    assert a.get_attribute("aria-label") == "A-Groove"
    assert b.get_attribute("aria-label") == "B-Tension"
    assert a.evaluate("a=>a.volume") == b.evaluate("b=>b.volume") == 1
    a.evaluate("a=>a.play()")
    assert "Groove" in page.inner_text("#rollLabel")
    b.evaluate("b=>b.play()")
    assert "Tension" in page.inner_text("#rollLabel")
    page.click("#arrange")
    assert page.locator("#bars").input_value() == "8"
    assert "City cycles require 0.8.5" in page.inner_text("#summary")
    page.select_option("#bars", "1")
    page.select_option("#bounce", "7")
    page.click("#render")
    page.wait_for_function("!document.querySelector('#work').disabled", timeout=90000)
    assert page.locator("audio").count() == 6, page.locator("#report").inner_text()
    check_backing(page, folder)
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
    print(engine.name, browser.version, "mock SysEx backups, migration, paste A/B, rotation, bank and scene A/B, playhead, score, WAV import, six and seven-stem ZIP, MIDI and mobile width passed", flush=True)
    browser.close()
    return path.read_bytes()


if __name__ == "__main__":
    with TemporaryDirectory() as tmp, sync_playwright() as p:
        chrome = check(p.chromium, Path(tmp))
        firefox = check(p.firefox, Path(tmp))
        assert chrome == firefox

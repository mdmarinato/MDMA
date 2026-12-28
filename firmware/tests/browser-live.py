#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the local capture page over simulated FM-1 MIDI and real WebM."""
import json
import os
from pathlib import Path

from playwright.sync_api import sync_playwright

LIVE = Path(__file__).resolve().parents[2] / "docs" / "live.html"
MOCK = """() => {
  const input={name:'MDMA FM-1',id:'fm1-in',state:'connected'};
  window.usb=(...data)=>input.onmidimessage({data:Uint8Array.from(data)});
  window.frame=()=>usb(240,125,66,83,3,247);
  window.red=()=>{
    usb(240,125,66,83,2,0,0,0,0,3,0,1,0,115,112,0,64,29,247);
    frame();
  };
  const output={name:'MDMA FM-1',id:'fm1-out',state:'connected',send(data){
    packets.push(data);
    if(window.failReaderReplay&&data[2]===83&&data[4]===3)throw Error('FM-1 output lost');
    if(data[2]===66&&data[4]===0){
      usb(240,125,66,83,1,2,112,1,112,1,0,247);
      if(data[6])red();
    }
  }};
  window.packets=[];
  window.portsMock={inputs:new Map([[input.id,input]]),outputs:new Map([[output.id,output]])};
  Object.defineProperty(navigator,'requestMIDIAccess',{value:async options=>{
    if(!options.sysex)throw Error('Missing SysEx');
    return portsMock;
  }});
}"""


def capture(page, audio):
    if audio:
        page.click("#sources")
        page.wait_for_selector("#audio option:nth-child(2)", state="attached")
        page.select_option("#audio", index=1)
        page.evaluate("""() => {
          navigator.mediaDevices.getUserMedia=async()=>{
            const ctx=window.cueFixtureContext=new AudioContext();
            await ctx.resume();
            const destination=ctx.createMediaStreamDestination(),osc=ctx.createOscillator(),gain=ctx.createGain();
            osc.connect(gain).connect(destination);
            const t=ctx.currentTime;
            gain.gain.setValueAtTime(0,t);
            gain.gain.setValueAtTime(.7,t+.35);
            gain.gain.setValueAtTime(0,t+.41);
            osc.start(t);osc.stop(t+.45);
            return destination.stream;
          };
        }""")
    page.click("#record")
    page.wait_for_selector("#mark:enabled")
    if not audio:
        page.evaluate("""() => {
          const token=packets.findLast(p=>p[2]===77&&p[3]===80&&p[4]===0)[5];
          const emit=(cmd,t,s,data)=>usb(240,125,77,80,cmd,t,...[0,1,2,3,4].map(i=>Math.floor(s/128**i)%128),...data,247);
          emit(2,token,7,[0,9]);
          emit(1,(token+1)&127,10,Array(92).fill(9));
          emit(1,token,4294967294,Array.from({length:92},(_,i)=>i));
          emit(2,token,1,[91,67,0,3]);
          emit(2,token,3,[92,42]);
        }""")
    page.evaluate("""() => {
      usb(144,60,110);
      usb(176,74,72);
      usb(248);
      usb(240,125,83,82,16,1,...new TextEncoder().encode("Filter 72"),247);
      usb(240,125,83,82,16,0,61,49,247);
      usb(240,125,77,68,77,65,1,2,3,247);
      usb(240,125,66,83,2,0,0,0,0,1,0,1,0,95,247);
      frame();
    }""")
    assert page.evaluate("full")  # Invalid rectangle requests a fresh frame.
    page.keyboard.press("m")
    page.wait_for_timeout(450)
    page.evaluate("""() => {
      const blank=[240,125,66,83,2,0,0,0,0,112,1,112,1];
      for(let n=57600;n>0;n-=2080){
        const value=Math.min(2080,n)-33;
        blank.push(96+(value>>7),value&127);
      }
      usb(...blank,247); frame();
    }""")
    assert page.evaluate("ctx.getImageData(0,0,1,1).data[0]") == 0
    page.wait_for_timeout(670)
    if audio:
        page.evaluate("""() => {
          portsMock.inputs.get('fm1-in').state='disconnected';
          portsMock.onstatechange();
        }""")
    else:
        page.click("#record")
    page.wait_for_selector("#downloads a")
    data = page.evaluate("""async () => {
       const [video,log,csv]=await Promise.all([...document.querySelectorAll('#downloads a')]
          .map(async a=>(await fetch(a.href)).blob()));
       const bytes=new Uint8Array(await video.arrayBuffer());
       const media=document.createElement('video');
       media.src=document.querySelector('#downloads a').href;
       await new Promise((ok,fail)=>{media.onloadeddata=ok;media.onerror=fail;});
       return {size:bytes.length, width:media.videoWidth, height:media.videoHeight,
           opus:new TextDecoder().decode(bytes).includes('A_OPUS'),
           log:await log.text(),csv:await csv.text()};
    }""")
    assert data["size"] > 500 and data["width"] == data["height"] == 720
    assert data["opus"] == audio
    log = json.loads(data["log"])
    assert log["audio"] == audio
    if audio:
        assert "map" not in log   # Old firmware / no telemetry response.
        assert log["syncCue"]["suggested"] and 120 <= log["syncCue"]["ms"] <= 800,log.get("syncCue")
    else:
        mapping=log["map"]
        assert mapping["version"]==1 and mapping["sampleRate"]==44100
        assert len(mapping["fields"])==92 and mapping["fields"][-1]=="VOCAL.yHalf"
        assert mapping["layers"][-2:]==["SAMPLE","VOCAL"]
        full,delta=mapping["records"]
        assert full["full"] and full["sample"]==4294967294 and full["values"]==list(range(92))
        assert not delta["full"] and delta["sample"]==1 and delta["changes"]==[[91,67],[0,3]]
        assert full["ms"]<=delta["ms"]
    assert page.evaluate("""() => {
      const starts=packets.filter(p=>p[2]===77&&p[3]===80&&p[4]===0);
      const last=starts.at(-1);
      return !!last&&packets.some(p=>p[2]===77&&p[3]===80&&p[4]===3&&p[5]===last[5]);
    }""")

    events = log["events"]
    assert [e["ms"] for e in events] == sorted(e["ms"] for e in events)
    assert events[0]["type"] == "begin" and events[-1]["type"] == "end"
    assert events[-1]["ms"] >= 1000
    assert any(e["type"] == "marker" for e in events)
    assert any(e["type"] == "CC" and e["a"] == 74 and e["b"] == 72 for e in events)
    assert "Filter 72" in data["csv"] and "'=1" in data["csv"]
    assert page.evaluate("stream===null")
    print("WebM", data["size"], "bytes, audio", audio, "and", len(events), "events")


def capture_mid_start_disconnect(page):
    page.evaluate("window.failReaderReplay=true")
    page.click("#record")
    page.wait_for_function("document.querySelector('#record').disabled", timeout=2500)
    assert "FM-1 output lost" in page.inner_text("#status")
    page.wait_for_selector("#downloads a[download$='.json']")
    log = page.evaluate("""async () => {
      const link=document.querySelector('#downloads a[download$=".json"]');
      return (await fetch(link.href)).json();
    }""")
    assert [log["events"][i]["type"] for i in (0,-1)] == ["begin","end"]
    assert page.evaluate("stream===null && recorder===null && !mapToken")


with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=os.environ.get("CHROMIUM"), args=[
        "--use-fake-device-for-media-stream", "--use-fake-ui-for-media-stream"])
    page = browser.new_page(viewport={"width": 1180, "height": 850})
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    page.on("dialog", lambda dialog: dialog.accept())
    page.route("https://localhost/live", lambda route: route.fulfill(path=LIVE,content_type="text/html"))
    page.goto("https://localhost/live")
    assert page.title() == "MDMA Live · FM-1 capture"
    if os.environ.get("LIVE_SCREEN"):
        page.screenshot(path=os.environ["LIVE_SCREEN"])
    page.evaluate(MOCK)
    page.click("#ports")
    page.click("#connect")
    page.wait_for_selector("#record:enabled")
    assert page.evaluate("ctx.getImageData(0,0,1,1).data[0]") == 255
    assert page.evaluate("ctx.getImageData(3,0,1,1).data[0]") == 255
    assert page.evaluate("ctx.getImageData(6,0,1,1).data[0]") == 255
    assert page.evaluate("!packets.some(p=>p[2]===77&&p[3]===80)")
    capture(page, False)
    page.set_viewport_size({"width": 320, "height": 700})
    capture(page, True)
    assert page.evaluate("document.documentElement.scrollWidth<=innerWidth")
    assert page.is_disabled("#record") and page.is_disabled("#connect")
    page.evaluate("portsMock.inputs.get('fm1-in').state='connected'; portsMock.onstatechange()")
    page.click("#connect")
    page.wait_for_selector("#record:enabled")
    page.select_option("#audio", "")
    capture_mid_start_disconnect(page)
    assert not errors, errors
    browser.close()
    print("FM-1 handshake, pixels, privacy blank, recording, exports, disconnect and mobile passed.")

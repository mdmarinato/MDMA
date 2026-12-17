#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run the emulator's render workload in two headless JS engines.

Pass an emulator dist directory and a candidate .fwsc. Requires Python
Playwright and both browser engines. This measures producer throughput,
not the OS device or a real AudioWorklet callback.
"""
import json
import os
import platform
import shutil
import sys
import tempfile
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from threading import Thread

from playwright.sync_api import sync_playwright

PROFILE = """async () => {
  const {jitImports} = await import('./jit.js');
  const bytes = await (await fetch('./candidate.fwsc')).arrayBuffer();
  const wasm = await (await fetch('./fm1_web.wasm')).arrayBuffer();
  let x;
  const jit={regions:0,failed:0,bytes:0,compileMs:0,compileMaxMs:0};
  x = (await WebAssembly.instantiate(wasm,{env:jitImports(()=>x,jit)})).instance.exports;
  x.fm1_jit(1,16); x.fm1_ahead(1024);
  const ptr=x.fm1_alloc(bytes.byteLength);
  new Uint8Array(x.memory.buffer,ptr,bytes.byteLength).set(new Uint8Array(bytes));
  if(x.fm1_boot_fwsc(ptr,bytes.byteLength,0,0,100))throw Error('Boot failed');
  let short=0,playing=false,peak=0;
  function render(sec){
    for(let i=0;i<44100*sec;i+=128){
      const n=x.fm1_render(128,1e8*(playing?1.5*128/44100:.02));
      if(x.fm1_halted())throw Error('Halted');
      if(n>0)playing=true;
      if(n<128)short++;
      for(const v of new Float32Array(x.memory.buffer,x.fm1_out_l(),n))peak=Math.max(peak,Math.abs(v));
    }
  }
  render(2);
  for(const k of [12,29,31,34,36]){x.fm1_key(k,1);render(.12);x.fm1_key(k,0);render(.12)}
  const mem=new DataView(x.memory.buffer);
  let mark=0;
  for(let i=0;i+20<mem.byteLength;i+=4)
    if(mem.getUint32(i)===0x0b111da9 && mem.getUint32(i+4)===0x42a711f7 && mem.getUint32(i+12,true))mark=i;
  if(!mark)throw Error('Missing timer');
  const count=()=>mem.getUint32(mark+12,true),late=()=>mem.getUint32(mark+16,true);
  const starved=x.fm1_starved(),before=count(),prior=late(),now=performance.now();
  peak=short=0;render(8);
  return {jit,blocks:count()-before,late:late()-prior,starved:x.fm1_starved()-starved,short,peak,
          speed:8000/(performance.now()-now)};
}"""


def main():
    dist, firmware = map(Path, sys.argv[1:])
    with tempfile.TemporaryDirectory() as tmp, sync_playwright() as playwright:
        for name in ("jit.js", "fm1_web.wasm"):
            shutil.copyfile(dist / name, Path(tmp) / name)
        shutil.copyfile(firmware, Path(tmp) / "candidate.fwsc")
        (Path(tmp) / "index.html").write_text("<!doctype html><title>Audio test</title>")
        handler = partial(SimpleHTTPRequestHandler, directory=tmp)
        with ThreadingHTTPServer(("127.0.0.1", 0), handler) as server:
            Thread(target=server.serve_forever, daemon=True).start()
            try:
                for name in ("chromium", "firefox"):
                    executable = os.getenv("CHROMIUM") if name == "chromium" else None
                    browser = getattr(playwright, name).launch(executable_path=executable)
                    page = browser.new_page()
                    page.goto(f"http://127.0.0.1:{server.server_port}/")
                    result = page.evaluate(PROFILE)
                    print(json.dumps(dict(os=platform.platform(), browser=name,
                                          version=browser.version, **result)), flush=True)
                    browser.close()
                    assert result["peak"] > 0 and result["blocks"] > 1300
                    assert not (result["short"] or result["late"] or result["starved"])
            finally:
                server.shutdown()


if __name__ == "__main__":
    main()

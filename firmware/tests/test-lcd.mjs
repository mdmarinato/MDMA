import assert from 'node:assert/strict';
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { flashPair, latestSave } from './emulator-flash.mjs';

const [webDir, firmware, captureDir] = process.argv.slice(2);
assert(webDir && firmware, 'Usage: node test-lcd.mjs WEB_DIR FIRMWARE.fwsc [SCREENSHOTS]');
const { jitImports } = await import(pathToFileURL(resolve(webDir, 'jit.js')));
let x;
const { instance } = await WebAssembly.instantiate(
  readFileSync(resolve(webDir, 'fm1_web.wasm')), { env: jitImports(() => x) });
x = instance.exports;
const bytes = readFileSync(firmware);
function copy(data) {
  const address = x.fm1_alloc(data.length);
  new Uint8Array(x.memory.buffer, address, data.length).set(data);
  return address;
}
function boot(mhz=100) {
  assert.equal(x.fm1_boot_fwsc(copy(bytes), bytes.length, 0, 0, mhz), 0);
  x.fm1_jit(1, 16);
  x.fm1_ahead(1024);
  x.fm1_lcd_timed?.(1);
}
boot();

function level(seconds) {
  let sum = 0;
  let samples = 0;
  for (let i = 0; i < seconds * 44100; i += 128) {
    const n = x.fm1_render(128, 50_000_000);
    const pcm = new Float32Array(x.memory.buffer, x.fm1_out_l(), n);
    for (const value of pcm) sum += value * value;
    samples += n;
  }
  assert.equal(x.fm1_halted(), 0);
  assert(samples > seconds * 44100 * 0.75, 'Insufficient audio samples');
  return Math.sqrt(sum / samples);
}

function tap(id) {
  x.fm1_key(id, 1);
  level(0.12);
  x.fm1_key(id, 0);
  level(0.12);
}

function lcd() {
  return new Uint16Array(x.memory.buffer, x.fm1_lcd(), 240 * 240);
}

function area(left, top, width, height) {
  const pixels = lcd();
  return Uint16Array.from({length: width * height}, (_, i) =>
    pixels[(top + Math.floor(i / width)) * 240 + left + (i % width)]);
}

function pixel(x, y) {
  return lcd()[y * 240 + x];
}

function capture(name) {
  if (!captureDir) return;
  mkdirSync(captureDir, {recursive:true});
  const rgb = Buffer.alloc(240 * 240 * 3);
  lcd().forEach((p, i) => {
    rgb[i * 3] = (p >> 11) * 255 / 31;
    rgb[i * 3 + 1] = ((p >> 5) & 63) * 255 / 63;
    rgb[i * 3 + 2] = (p & 31) * 255 / 31;
  });
  writeFileSync(resolve(captureDir, `native-${name}.ppm`),
    Buffer.concat([Buffer.from('P6\n240 240\n255\n'), rgb]));
}

function turn(encoder, delta, seconds = 0.4) {
  x.fm1_enc(encoder, delta);
  level(seconds);
}

function changeSkin() {
  level(.36);
  tap(7);tap(7);tap(7); // ADVANCED anchors the row; one GLO returns to the GLO list.
  turn(0,2,.2);turn(1,-1,.2); // From the final ADVANCED row, wrap to SKIN.
  turn(0,-1,.2);tap(7);level(.36); // Restore first GLO row; leave the double-tap window.
}

function seqTransfer(octave) {
  x.fm1_key(11, 1); level(.12);
  tap(octave);
  x.fm1_key(11, 0); level(.18);
}

function editWith(button,settle=true) {
  x.fm1_key(6,1);level(.05);
  x.fm1_key(button,1);level(.08);
  x.fm1_key(button,0);level(.05);
  x.fm1_key(6,0);level(settle ? .25 : .1);
}
function detail(settle=true){editWith(2,settle)}
function shortEdit(settle=true) {
  x.fm1_key(6, 1);
  level(0.05);
  x.fm1_key(6, 0);
  level(settle ? 0.4 : 0.10);
}

const box = (top, height) => area(8, top, 224, height);
const sceneRows = () => box(42, 148);
const mixer = () => box(211, 24);
const headerCity = () => area(8, 22, 60, 13);

// Check the animated build at native panel resolution with timed LCD DMA.
const hasInk = color => lcd().includes(color);
assert.equal(level(.09),0);
const burst=box(0,176);
assert(level(.8)>.0005,'Missing spoken startup');
assert.notDeepEqual(box(0,176),burst);
assert(hasInk(0xffa0) && hasInk(0xf882), 'Missing yellow title or red banner');
assert(area(10,211,220,7).some(p=>p!==0),'Missing caption');
capture('boot');
level(2.5);
assert(!hasInk(0xffa0),'Splash did not exit');
assert(level(0.3) < 0.0001, 'Layers active at boot');
assert.notDeepEqual(box(3,18),box(38,18),'Missing title');
for (let row = 0; row < 8; row++)
  assert.notEqual(pixel(224, 42 + row * 19), pixel(224, 58 + row * 19), 'Missing layer row');
const idleRevision = x.fm1_lcd_revision();
level(0.4);
assert.equal(x.fm1_lcd_revision(), idleRevision, 'Idle HOME redrew without a state change');
capture('home');
const initialHome=box(0,238);
if(process.env.MDMA_STRIP_NAV_SMOKE){
  for(const mhz of [60,100]){
    boot(mhz);level(2);
    const title=()=>area(8,4,68,18),context=()=>area(74,24,70,14);
    const list=title();
    tap(11);const seq=title();
    turn(5,5);const sparks=context();
    turn(0,1);const voice=context();assert.notDeepEqual(sparks,voice);
    turn(0,1);assert.notDeepEqual(voice,context(),'SEQ stuck at Vocal');
    turn(0,-1);assert.deepEqual(voice,context());
    tap(11);assert.deepEqual(title(),list,'SEQ failed to return to LIST');
    const modes=()=>area(82,154,48,36),before=modes();
    turn(1,1);assert.notDeepEqual(modes(),before,'LIST ALGORITHM stuck');
    const rows=()=>area(6,154,228,36),focus=rows();
    turn(0,1);assert.notDeepEqual(rows(),focus,'LIST SELECT stuck');
    turn(0,-1);tap(11);tap(8);assert.deepEqual(title(),list);
    turn(0,3);detail();
    for(const page of ['EDIT','ROUTES']){
      const views=new Set();
      for(let i=0;i<8;i++){views.add(context().join(','));tap(1);}
      assert.equal(views.size,8,page+' must reach all eight rows');
      if(page==='EDIT')tap(5);
    }
    tap(8);tap(7);turn(0,3);const global=box(40,166);
    tap(1);assert.notDeepEqual(box(40,166),global);
    tap(0);assert.deepEqual(box(40,166),global,'SYSTEM failed to return');
    assert.equal(x.fm1_cpu1_fault(),0);
    console.log(mhz+' MHz: SEQ, LIST encoders, EDIT, ROUTES and SYSTEM passed');
  }
  process.exit(0);
}
if(process.env.MDMA_GLOBAL_SMOKE){
  tap(7);level(.4);
  const rows=new Set();
  const first=box(40,170);
  for(let i=0;i<18;i++){
    const row=box(40,170);
    rows.add(row.join(','));
    capture('global-'+i);
    x.fm1_key(7,1);level(.62);
    assert.notDeepEqual(box(40,170),row,'Missing GLO help '+i);
    x.fm1_key(7,0);level(.15);
    assert.deepEqual(box(40,170),row,'GLO help lost row '+i);
    turn(0,1,.15);
  }
  assert.equal(rows.size,18);
  assert.deepEqual(box(40,170),first,'GLO did not wrap to Clock');
  console.log('18 GLO rows, contextual Help return and wrap passed.');
  process.exit(0);
}
if(process.env.MDMA_SESSION_ARP_SMOKE){
  // Verify safe session ARP inspection on both clocks.
  for (const mhz of [100,60]) {
    boot(mhz);level(2);
    turn(0,-2);level(.3); // empty Sample
    const home=area(8,5,35,9), sample=area(6,173,228,17);
    tap(10);level(.3);
    const arp=area(8,5,35,9);
    assert.notDeepEqual(arp,home,'empty Sample did not open ARP inspection');
    capture('empty-sample-arp-'+mhz);
    const blocker=area(6,215,228,20);
    turn(2,1);level(.3);
    assert.deepEqual(area(6,215,228,20),blocker,'knob turn lost Sample ARP blocker');
    capture('empty-sample-arp-after-knob-'+mhz);
    turn(2,-1);level(.3);
    tap(3); // attempts to enable ARP
    x.fm1_key(14,1);assert.equal(level(.5),0,'empty Sample ARP sounded unexpectedly');
    x.fm1_key(14,0);level(.3);
    tap(10);level(.3);
    assert.deepEqual(area(8,5,35,9),home,'ARP did not return to LIST');
    assert.deepEqual(area(6,173,228,17),sample,'empty Sample status altered by ARP');
    // Active looping vocal can inspect ARP without replacing the performance.
    turn(0,-1);turn(1,1);tap(3);assert(level(.5)>.0005,'Vocal LOOP inactive');
    tap(10);level(.3);
    const active=level(.5);
    assert(active>.0005,'ARP inspection stopped active vocal');
    const vocalReady=area(6,215,228,20);
    turn(2,1);level(.3);
    assert.deepEqual(area(6,215,228,20),vocalReady,'knob turn lost Vocal ARP controls');
    capture('active-vocal-arp-after-knob-'+mhz);turn(2,-1);level(.3);
    x.fm1_key(14,1);assert(level(.5)>.0005,'active Vocal ARP silent');
    x.fm1_key(14,0);level(.3);
    tap(10);level(.3);tap(3);
    assert(level(.7)<.0001,'Vocal did not stop following ARP return');
    assert.equal(x.fm1_cpu1_fault(),0,'CPU1 fault');
    console.log(mhz+' MHz: empty Sample and active Vocal ARP inspection and return passed');
  }
  process.exit(0);
}
if(process.env.MDMA_SESSION_MOD_SMOKE){
  const cards=()=>area(8,210,223,26);
  turn(0,5);
  for(const strip of ['vocal','sample']){
    level(.28);const resting=cards();
    for(const [name,key,encoder] of [['env',4,2],['lfo',5,4]]){
      tap(key);
      const neutral=cards();
      turn(encoder,32);
      assert.notDeepEqual(cards(),neutral,strip+' '+name+' ignored encoder');
      capture(strip+'-'+name);
      turn(encoder,-32);
      assert.deepEqual(cards(),neutral,strip+' '+name+' failed to restore');
    }
    const mode=()=>area(88,154,40,36),playback=mode();
    const slotA=cards();turn(1,1);
    assert.deepEqual(mode(),playback,strip+' LFO ALGORITHM changed playback mode');
    turn(4,25);assert.notDeepEqual(cards(),slotA,strip+' LFO slot B ignored depth');
    turn(1,-1);assert.deepEqual(cards(),slotA,strip+' slot A changed while editing B');
    turn(1,1);turn(4,-25);turn(1,-1);
    tap(5);level(.28);
    assert.deepEqual(cards(),resting,strip+' LFO did not return to previous bank');
    tap(5);tap(4);tap(4);level(.28);
    assert.deepEqual(cards(),resting,strip+' ENV did not return to previous bank');
    turn(0,1);
  }
  console.log('Vocal and Sample ENV/LFO values and both return paths restored.');
  process.exit(0);
}
function sessionBankTurn(detents){
  x.fm1_key(2,1);level(.12);turn(0,detents);x.fm1_key(2,0);level(.25);
}
if(process.env.MDMA_SESSION_VU_SMOKE){
  turn(0,-3); // Vocal
  const mode=()=>area(88,154,40,36), status=()=>area(128,154,43,36);
  for(const skin of ['fractal','prisma','classic']){
    if(skin!=='fractal'){changeSkin();turn(0,-2);level(.3);}
    capture(skin+'-before');
    const idle=status();
    turn(1,1);tap(3);level(.3); // LOOP; starts local speech without a radio source
    const running=status(), vu=()=>area(171,161,55,6);
    const first=vu();
    let moved=false;
    for(let i=0;i<8;i++){
      level(.15);
      assert.deepEqual(status(),running,skin+' meter drew over ON/OFF');
      if(vu().some((p,n)=>p!==first[n]))moved=true;
    }
    if(!moved)assert(new Set(first).size>1,skin+' Vocal VU stayed blank');
    capture(skin+'-playing');
    tap(3);level(.6);turn(1,-1);
    assert.deepEqual(status(),idle,skin+' did not restore OFF');
    turn(0,1);level(.3);
    const prior=mode(),sampleStatus=status(),modes=new Set();
    for(let i=0;i<3;i++){
      modes.add(mode().join(','));
      turn(1,1);level(.2);
      assert.deepEqual(status(),sampleStatus,skin+' Sample mode changed OFF state');
    }
    assert.equal(modes.size,3,skin+' Sample did not expose all three playback modes');
    assert.deepEqual(mode(),prior,skin+' Sample mode did not wrap');
    turn(0,-1);
  }
  console.log('Vocal live VU stays out of status column and Sample modes wrap on all skins.');
  process.exit(0);
}
if(process.env.MDMA_LIST_SMOKE){
  // Bass -> Sparks -> Vocal -> empty Sample -> Drums, including reverse wrap.
  // Compare the actual controls across HOME switches, not just the titles.
  const cards = () => area(8,210,223,26);
  for (const view of ['list','map','mixer']) {
    turn(0,4);
    const sparks=cards();
    turn(0,1);
    const vocal=cards();
    assert.notDeepEqual(vocal,sparks,view+' missing Vocal focus');
    sessionBankTurn(3);assert.notDeepEqual(cards(),vocal,view+' missing Voice SOUND');
    sessionBankTurn(-3);assert.deepEqual(cards(),vocal,view+' Vocal MIX return');
    turn(0,1);
    const sample=cards();
    assert.notDeepEqual(sample,vocal,view+' missing Sample focus');
    turn(2,-20);assert.notDeepEqual(cards(),sample,view+' empty Sample level');
    turn(2,20);assert.deepEqual(cards(),sample,view+' restore level');
    turn(0,1);assert.notDeepEqual(cards(),sample,view+' wrap to Drums');
    turn(0,-1);assert.deepEqual(cards(),sample,view+' reverse to Sample');
    tap(8);assert.deepEqual(cards(),sample,view+' HOME dropped Sample');
    turn(0,-1);assert.deepEqual(cards(),vocal,view+' reverse to Vocal');
    turn(0,3);
  }
  for(const skin of ['fractal','prisma','classic']){
    if(skin!=='fractal')changeSkin();
    const rows=()=>Array.from({length:8},(_,index)=>area(6,40+19*index,228,17));
    const initial=rows();
    capture(skin+'-home');
    turn(0,4);
    for(const [index,name] of [[5,'sparks'],[6,'vocal'],[7,'sample']]){
      if(index!==5)turn(0,1);
      capture(skin+'-'+name);
      const current=rows();
      for(let i=0;i<8;i++){
        assert(new Set(current[i]).size>=3,skin+' missing row '+i);
        if(i===index || i===1)assert.notDeepEqual(current[i],initial[i],skin+' focus '+name);
        else assert.deepEqual(current[i],initial[i],skin+' shifted row '+i);
      }
    }
    turn(0,2);assert.deepEqual(rows(),initial,skin+' wrap to Bass');
  }
  console.log('Eight fixed LIST rows and SPARKS, VOCAL, SAMPLE focus passed on all three skins.');
  process.exit(0);
}
if(process.env.MDMA_SAVE_WITH_VOCAL_SMOKE){
  turn(0,-3);turn(1,1);tap(3);
  assert(level(.4)>.0005,'Vocal LOOP was not playing');
  const prior=x.fm1_flash_revision();
  tap(9);tap(1);capture('save-review-vocal');
  tap(0);
  assert.equal(x.fm1_flash_revision(),prior,'Cancel wrote to flash');
  assert(level(.4)>.0005,'Cancel stopped the Vocal LOOP');
  tap(1);tap(1);level(2.3);
  assert(x.fm1_flash_revision()>prior && !x.fm1_flash_busy(),'Vocal blocked the save');
  assert.equal(latestSave(flashPair(x),'MGR7').sequence,1);
  assert(level(.5)<.0001,'Local Vocal did not stop for the save');
  console.log('Manual SAVE stopped Vocal LOOP and verified the project write.');
  process.exit(0);
}
if(process.env.MDMA_FACTORY_SMOKE){
  // Make a real MDMA project record and a real preferences record first.
  tap(9);tap(1);tap(1);level(2);
  assert.equal(latestSave(flashPair(x),'MGR7').sequence,1);
  tap(8);tap(9);turn(0,1);tap(1);tap(1);level(2);
  assert.equal(latestSave(flashPair(x,2),'MGR7',2).sequence,1,'No internal backup to erase');
  tap(8);
  tap(7);turn(0,15);turn(1,1);level(2);
  const block=(at,n)=>Buffer.from(new Uint8Array(x.memory.buffer,x.fm1_flash()+at,n));
  assert(!block(0xd2000,8192).every(b=>b===255),'No preferences to erase');
  turn(0,2);tap(1);turn(0,-1); // Advanced, last row: Factory Reset.
  const before=x.fm1_flash_revision();
  const firmwareBefore=block(0x200,4096);
  tap(1);tap(1);assert.equal(x.fm1_flash_revision(),before,'OCT+ erased without SEL');
  tap(0);assert.equal(x.fm1_flash_revision(),before,'Cancel wrote to flash');
  if(process.env.MDMA_FACTORY_UNKNOWN){
    const validMain=block(0xb1000,4096);
    const other=new Uint8Array(x.memory.buffer,x.fm1_flash()+0xb2000,1);
    other[0]=0x5a;
    tap(1);tap(3);
    assert.equal(block(0xb2000,1)[0],0x5a,'Unknown sector was erased');
    assert.equal(x.fm1_flash_revision(),before,'Factory preflight wrote before checking every slot');
    assert.deepEqual(block(0xb1000,4096),validMain);
    console.log('Factory reset refused an unowned sector without writing to flash.');
    process.exit(0);
  }
  const protectedTail=block(0xfa000,8192);
  tap(8);tap(12);assert(level(.35)>.001,'Test expected the groove still playing');
  tap(7);tap(1);tap(1);capture('factory-confirm');
  x.fm1_key(3,1);level(.18);capture("factory-after-sel");x.fm1_key(3,0);level(3.8);capture("factory-after-reboot");
  for(const [at,n] of [[0xb1000,8192],[0xf4000,24576],[0xd2000,8192]])
    assert(block(at,n).every(b=>b===255),'MDMA user area not erased: '+at.toString(16));
  assert.deepEqual(block(0x200,4096),firmwareBefore,'Firmware sector changed during reset');
  assert.deepEqual(block(0xfa000,8192),protectedTail,'Unowned return area changed during reset');
  console.log('Factory Reset confirmation, cancellation, user sectors and firmware protection passed.');
  process.exit(0);
}
if(process.env.MDMA_CITY_SOUND_SMOKE){
  const soundRows=()=>area(110,54,108,61);
  tap(2);tap(2); // FX double tap -> TOOLS.
  turn(0,1);tap(1);
  capture('city-sound');
  turn(6,1);const other=soundRows();turn(6,-1);
  const original=soundRows();turn(1,1);
  const alien=soundRows();assert.notDeepEqual(original,alien);
  turn(6,1);assert.deepEqual(other,soundRows(),'Sound mode leaked to the next city');
  turn(6,-1);assert.deepEqual(alien,soundRows(),'Sound mode was lost when returning to the city');
  const title=area(8,5,35,9);
  turn(0,2);tap(1);assert.notDeepEqual(title,area(8,5,35,9));
  tap(6);assert.deepEqual(title,area(8,5,35,9));capture('city-sound-back');
  console.log('Native city Sound menu keeps HOLD / ALIEN local to the selected city.');
  process.exit(0);
}
if(process.env.MDMA_EMPTY_SAMPLE_SMOKE){
  turn(0,-2);
  const empty=area(6,154,228,36), title=area(8,5,35,9);
  capture('sample-empty');
  const mode=()=>area(87,173,41,17),status=()=>area(128,173,43,17);
  const chop=mode(),stillEmpty=status();
  turn(1,1);assert.notDeepEqual(mode(),chop,'Sample ALGORITHM did not change playback mode');
  assert.deepEqual(status(),stillEmpty,'Choosing playback mode changed the take status');
  turn(1,-1);assert.deepEqual(mode(),chop);
  tap(6);assert.notDeepEqual(title,area(8,5,35,9),'EDIT did not open Capture');
  tap(8);assert.deepEqual(title,area(8,5,35,9));
  detail();assert.notDeepEqual(title,area(8,5,35,9),'EDIT+FX did not open Capture');
  tap(8);assert.deepEqual(title,area(8,5,35,9));
  tap(3);assert.notDeepEqual(title,area(8,5,35,9));capture('sample-radio');
  tap(13);const captureTitle=area(8,5,35,9);
  assert.notDeepEqual(title,captureTitle);tap(0);tap(0);
  assert.deepEqual(empty,area(6,154,228,36));capture('sample-empty-return');
  tap(13);assert.deepEqual(area(8,5,35,9),captureTitle,'REC should open Capture directly');
  const input=()=>area(100,108,125,27), deck=()=>area(10,140,220,30);
  const radio=input(),off=deck();
  turn(4,1);const bluetooth=input();assert.notDeepEqual(bluetooth,radio);
  turn(5,1);assert.notDeepEqual(deck(),off);assert.deepEqual(input(),bluetooth);
  capture('sample-bluetooth-deck');
  turn(4,1);assert.notDeepEqual(input(),bluetooth);assert.notDeepEqual(input(),radio);
  turn(5,-1);assert.deepEqual(deck(),off);capture('sample-usb');
  turn(4,-1);turn(4,-1);assert.deepEqual(input(),radio);
  tap(12);assert(lights()[12]>.04,'PLAY in Capture did not start the groove');
  tap(24);  // black 5: drums, with Capture still open
  assert(lights()[24]<.02 && lights()[12]>.04,'Black drum key did not toggle in Capture');
  tap(24);tap(12);assert(lights()[12]<.02,'PLAY in Capture did not stop drums/bass');
  tap(8);assert.deepEqual(empty,area(6,154,228,36));
  sessionBankTurn(3); // SOUND can be adjusted before the first recording.
  const levelCard=()=>area(8,210,55,26);
  const original=levelCard();
  turn(2,-40);
  assert.notDeepEqual(levelCard(),original,'Empty SAMPLE ignored SOUND level');
  capture('sample-sound');
  x.fm1_key(7,1);level(.7);capture('sample-sound-help');
  x.fm1_key(7,0);level(.3);sessionBankTurn(-3);

  // Start the groove on a synth strip, then move the deck to Bluetooth
  // with no receiver. HOME must keep the balance and its visible warning.
  tap(12);
  assert(level(.5)>.001,'Missing local mix before DECK');
  const context=()=>area(63,25,64,11);
  const ordinary=context();
  tap(13);turn(5,101,1.4);tap(8);level(.3);
  const warning=context();
  assert.notDeepEqual(warning,ordinary,'Missing DECK context');
  for(const view of ['list','map','mixer']){
    assert.equal(level(.5),0,'HOME changed DECK balance in '+view);
    assert.deepEqual(context(),warning,'Missing DECK context in '+view);
    capture('deck-'+view);
    tap(8);
  }
  tap(13);turn(5,-101,1.4);
  assert(level(.5)>.001,'DECK OFF failed to restore the local mix');
  tap(8);level(.3);
  assert.deepEqual(context(),ordinary,'Stale DECK context');
  console.log('SAMPLE input, SOUND, DECK routing, warning and recovery passed.');
  process.exit(0);
}
if(process.env.MDMA_VOCAL_SEQ_SMOKE){
  turn(0,-3);
  const list=box(40,199);
  const mix=area(8,195,224,40);
  tap(2);level(.32);assert.notDeepEqual(mix,area(8,195,224,40));
  tap(2);level(.32);assert.notDeepEqual(mix,area(8,195,224,40));
  tap(2);level(.32);assert.deepEqual(mix,area(8,195,224,40));
  const sessionRows=area(6,154,228,36);
  const voiceCards=area(8,210,223,26);
  turn(0,2);assert.notDeepEqual(sessionRows,area(6,154,228,36));
  turn(0,-2);assert.deepEqual(voiceCards,area(8,210,223,26));
  tap(11);
  const once=box(42,166);
  assert.notDeepEqual(once,list);
  const grid=()=>area(10,88,224,23);
  const locked=grid();tap(1);assert.deepEqual(grid(),locked);
  turn(1,2);
  const first=grid();turn(0,1);tap(1);assert.notDeepEqual(grid(),first);
  tap(10);
  const arp=box(42,166);assert.notDeepEqual(arp,once,'Vocal SEQ did not open ARP');
  x.fm1_key(14,1);
  assert(level(.6)>.0005,'Vocal ARP did not generate audible words');
  x.fm1_key(14,0);level(.4);
  tap(10);assert.notDeepEqual(box(42,166),arp,'ARP did not return to Vocal SEQ');
  tap(11);assert.notDeepEqual(box(42,166),once);
  console.log('Vocal SEQ entry, read-only PUNCH, BEAT hit editing and return passed.');
  process.exit(0);
}
if(process.env.MDMA_MASTER_FX_SMOKE){
  tap(12);
  for(const layer of ['synth','vocal']){
    if(layer==='vocal')turn(0,-3);
    const original=mixer();
    if(layer==='synth'){
      x.fm1_key(6,1);level(.5);assert.deepEqual(mixer(),original,'EDIT armed a live effect');
      x.fm1_key(6,0);level(.4);
    }
    x.fm1_key(2,1);assert(level(.6)>.0001,'FX hold interrupted the backing');
    capture('master-ready-'+layer);
    const armed=mixer();assert.notDeepEqual(armed,original,'FX hold did not open live controls: '+layer);
    turn(2,-12,.26);turn(3,10,.22);
    assert.notDeepEqual(mixer(),armed,'Live controls did not move: '+layer);
    capture('master-active-'+layer);
    x.fm1_key(2,0);level(.5);assert.deepEqual(mixer(),original,'Resting bank changed: '+layer);
  }
  console.log('LIVE MASTER FX hold, movement and release passed on synth and Vocal focus.');
  process.exit(0);
}
// Use the real PI32v2 image and two reserved sectors for a short boot,
// editing and wake-up check. The regular tour stays independent.
if(process.env.MDMA_DISPLAY_SMOKE){
  // The 15-pixel mark follows INTRO and repeats on the selected BASS row.
  const mark=()=>area(92,5,15,16);
  const factory=mark();
  assert(factory.some(Boolean) && new Set(factory).size!==4,'Fresh boot did not show Fractal');
  changeSkin();
  const prism=mark();
  assert(!prism.includes(0xffff) && new Set(prism).size===4,'Missing three prism waves');
  assert.equal(pixel(92,5),0,'Unexpected prism triangle');
  assert(pixel(106,5) && pixel(106,20),'Prism waves must reach Fractal bounds');
  assert.equal(pixel(66,63),0,'Missing prism wave on the selected strip');
  turn(0,-3);capture('vocal');
  tap(6);capture('vocal-editor');
  tap(13);tap(1);turn(0,1);tap(1);capture('vocal-ab');
  x.fm1_key(3,1);assert(level(.10)>.0001,'Applying text did not play the phrase');
  x.fm1_key(3,0);level(.8);assert(level(.2)<.0001);
  turn(0,3);

  changeSkin();capture('classic-home');
  assert(mark().every(p=>!p),'Classic should have no skin icon');
  assert(pixel(148,6) && pixel(154,12) && pixel(188,19),'Classic transport bounds');
  assert(area(148,20,41,3).every(p=>!p),'Classic steps below tempo');
  tap(12);level(.15);
  const classicStep=area(148,16,41,4);
  assert(pixel(148,6) && !pixel(154,6),'Classic play icon');
  level(.35);
  assert.notDeepEqual(area(148,16,41,4),classicStep,'Classic steps stalled');
  assert(area(148,20,41,3).every(p=>!p),'Partial redraw below tempo');
  tap(12);level(.3);
  changeSkin();capture('fractal-home');
  assert(mark().some(Boolean) && !mark().includes(0xffff),'Missing Fractal icon');
  const fractalHome=box(0,238);
  tap(7);turn(0,-3);capture('fractal-display');
  const flashBefore=x.fm1_flash_revision();
  turn(1,1,.2); // Silent startup.
  turn(0,-3,.2);turn(1,1,.2); // Saver Style: LOGO.
  turn(0,-3,.2);turn(1,-2,.2); // Idle: one minute.
  level(1.8);capture('display-saved');
  assert(x.fm1_flash_revision()>flashBefore && !x.fm1_flash_busy(),'Display preferences did not commit');
  const snapshot=Buffer.alloc(8200);
  for(let i=0;i<2;i++){
    const address=0xd2000+4096*i;
    snapshot.writeUInt32LE(address,4100*i);
    snapshot.set(new Uint8Array(x.memory.buffer,x.fm1_flash()+address,4096),4100*i+4);
  }
  boot();assert.equal(x.fm1_flash_restore(copy(snapshot),snapshot.length),0);
  assert.equal(level(3.6),0,'Silent Startup did not survive a reboot');
  assert.deepEqual(box(0,238),fractalHome,'Stored skin or Silent Startup lost');
  level(57.3);capture('saver');
  const logo=box(0,238);
  assert.notDeepEqual(logo,fractalHome,'1-minute idle interval was lost');
  assert(logo.some(Boolean),'Screen saver drew no pixels');
  assert(logo.includes(0x581e),'Splash background did not survive a reboot');
  level(.4);assert.notDeepEqual(box(0,238),logo,'Logo did not move');
  tap(7);capture('wake');assert.notDeepEqual(box(0,238),fractalHome,'GLO lost during wake');
  turn(0,-5);tap(1);level(.2);
  const preview=box(0,238);
  level(.35);assert.notDeepEqual(box(0,238),preview,'Manual preview did not move');
  tap(8);level(.3);assert.deepEqual(box(0,238),fractalHome);
  tap(12);level(.5);const step=area(138,18,41,4);
  level(.35);assert.notDeepEqual(area(138,18,41,4),step);
  tap(7);level(.25);const menuStep=area(138,18,41,4);
  level(.35);assert.notDeepEqual(area(138,18,41,4),menuStep);
  tap(8);level(.25);
  const dark=area(232,212,6,5);
  tap(7);turn(0,1);turn(1,1); // START SAVER plus one row -> Wallpaper Light.
  tap(8);level(.25);
  assert.deepEqual(area(232,212,6,5),dark.map(p=>p^0xffff),'Light wallpaper did not invert Dark');
  console.log('Voice, display preferences, silent reboot, logo, wallpaper, wake and steps passed.');
  process.exit(0);
}
// Read the emulator's duty cycles, including the scanner's dim pulse.
function lights(){
  x.fm1_leds();level(.2);
  return Array.from(new Float32Array(x.memory.buffer,x.fm1_leds(),41));
}
if(process.env.MDMA_CLOCK_LOSS_SMOKE){
  // The PLAY lamp follows the Drums/Bass pair; both are off at boot.
  // Arm a groove before selecting external clock so this lamp can test
  // transport, rather than treating an intentionally empty mix as stopped.
  tap(12);level(.4);
  assert(lights()[12]>.04,'Could not arm Drums/Bass for the TRS test');
  // UART MIDI is the TRS input, not USB. Select TRS from GLO > CLOCK.
  tap(7);turn(1,-1);tap(7);capture('clock-wait');
  const pulse=()=>{x.fm1_midi(0xf8);level(.021)};
  function pulses(){for(let i=0;i<24;i++)pulse()}
  assert(lights()[12]<.02,'Selecting TRS started playback');
  pulses();assert(lights()[12]<.02,'Clock pulses started playback without START');
  x.fm1_midi(0xfa);pulses();capture('clock-start');
  assert(lights()[12]>.04,'TRS START did not start playback');
  // Observe before and after the watchdog without assuming that an
  // audio sample window and the emulated timer advance at the same rate.
  const lastPulse=x.fm1_ms();
  level(.06);assert(lights()[12]>.04,'Transport stopped before 500 ms');
  assert(x.fm1_ms()-lastPulse<475,'Early observation window exceeded');
  level(.25);assert(lights()[12]<.02,'Transport did not stop after losing TRS clock');
  pulses();assert(lights()[12]<.02,'Bare F8 restarted transport after loss');
  x.fm1_midi(0xfb);pulses();
  assert(lights()[12]>.04,'Explicit CONTINUE did not restart transport');
  x.fm1_midi(0xfc);pulses();
  assert(lights()[12]<.02,'Explicit STOP did not hold with ongoing clock');
  assert(lights()[13]<.02,'Clock actions armed REC');
  console.log('TRS pulses, timeout, bare F8, explicit CONTINUE/STOP and REC isolation passed.');
  process.exit(0);
}
if(process.env.MDMA_MIDI_RELEASE_SMOKE){
  function midi(...bytes){for(const b of bytes)x.fm1_midi(b);level(.08)}
  level(3.8);
  const idle=level(.2);
  midi(0x91,48,105);
  const held=level(.5);
  midi(0xb2,123,0);
  const wrong=level(.35);
  midi(0xb1,123,0);
  level(.8);
  const cleared=level(.25);
  midi(0x81,48,0);
  level(.8);
  const noteOff=level(.25);
  console.log(JSON.stringify({idle,held,wrong,cleared,noteOff}));
  assert(held>idle+.003,'held bass note is not distinguishable from idle');
  assert(wrong>held*.5,'wrong channel released bass prematurely');
  assert(noteOff<held*.05,'explicit Note Off did not release bass');
  assert(cleared<held*.05,'CC123 failed to release held bass');
  process.exit(0);
}
if(process.env.MDMA_BACKUP_DURING_PLAY_SMOKE){
  tap(12);
  assert(lights()[12]>.04,'Transport failed to start');
  tap(9);turn(0,1);tap(1);capture('city-backup-review-playing');
  assert(lights()[12]>.04,'Review stopped playback');
  const prior=x.fm1_flash_revision();
  tap(0);
  assert(x.fm1_flash_revision()===prior && lights()[12]>.04,'Cancel stopped playback or wrote flash');
  tap(1);tap(1);level(2.3);
  assert(lights()[12]<.02,'Confirmed backup left playback active');
  assert(x.fm1_flash_revision()>prior && !x.fm1_flash_busy(),'Backup did not finish');
  assert.equal(latestSave(flashPair(x,2),'MGR7',2).sequence,1);
  console.log('City backup review and cancel preserve playback; confirmation stops and verifies flash.');
  process.exit(0);
}
if(process.env.MDMA_OP11_STAGE_SMOKE){
  const layers=[24,27,29,31,34,36];
  const active=()=>layers.filter(k=>lights()[k]>.04);
  for(const layer of layers){
    boot();level(4);
    tap(39);assert.deepEqual(active(), layers, 'OP11 did not activate six synth layers');
    tap(39);assert.deepEqual(active(), [], 'OP11 did not mute six synth layers');
    tap(layer);assert.deepEqual(active(), [layer], 'OP11 OFF did not allow the selected layer to reactivate: '+layer);
    assert(lights()[39]>.04,'OP11 did not indicate reactivated layer');
    tap(39);assert.deepEqual(active(), [],'OP11 did not mute solo synth');
    tap(39);assert.deepEqual(active(), [layer],'OP11 did not recall solo synth');
    assert.equal(x.fm1_cpu1_fault(),0);
  }
  boot();level(4);tap(39);
  assert.deepEqual(active(),layers, 'Initial OP11 all layers');
  tap(7);turn(0,4);
  const names=new Set();
  for(let i=0;i<5;i++){
    tap(1);tap(1);
    const city=Array.from(headerCity()).join(',');
    assert(!names.has(city),'Generated city was not selected');
    names.add(city);
    tap(7);
  }
  level(.4);tap(7);
  assert.equal(lights()[7]<.02,true,'GLO did not return to stage');
  assert.deepEqual(active(),[],'Generation should stop playback for a quiet city change');
  tap(39);assert.deepEqual(active(),layers,'OP11 failed to start mix at eight cities');
  tap(39);assert.deepEqual(active(),[],'OP11 failed to mute at eight cities');
  tap(34);assert.deepEqual(active(),[34],'Lead did not reactivate at eight cities');
  tap(39);assert.deepEqual(active(),[],'OP11 failed to mute Lead');
  tap(39);assert.deepEqual(active(),[34],'OP11 failed to recall Lead');
  console.log('Eight-city stage generation and OP11 Lead reactivation passed.');
  console.log('OP11 OFF -> individual layer ON and OFF/recall verified in actual firmware: 6/6');
  process.exit(0);
}
if(process.env.MDMA_OP11_MIX_SMOKE){
  const lamps=()=>lights();
  const on=id=>lamps()[id]>.04;
  const heading=()=>area(8,4,124,16);
  // Actual panel key IDs: OP11=39, Drum=24, Bass=27.
  tap(24);
  assert(on(24) && !on(27) && on(12));
  tap(12);
  assert(!on(24) && !on(27) && !on(12),'PLAY swapped partial transport instead of stopping');
  tap(12);
  assert(on(24) && on(27) && on(12));
  tap(11);
  tap(24);
  assert(!on(24) && on(27),'SEQ black 5 did not mute only its lane');
  tap(39);
  assert(!on(39) && !on(12),'SEQ OP11 left the rhythm running');
  tap(39);
  assert(on(39) && on(12) && !on(24) && on(27),'OP11 did not restore mix without changing lane mutes');
  tap(8);tap(12);tap(8);tap(8);
  level(.4);
  const mix=heading();capture('mix-baseline');
  tap(3);level(.35);
  const menu=heading();capture('mix-menu');
  assert.notDeepEqual(menu,mix,'SEL did not open MIX.MENU');
  for(let i=0;i<8;i++){
    tap(1);
    if(i<3 || i===7){
      assert.notDeepEqual(heading(),menu,'Tool '+i+' failed to open');
      capture('mix-tool-'+i);
      tap(0);level(.35);
    }
    capture('mix-back-'+i);
    assert.deepEqual(heading(),menu,'Tool '+i+' failed to return to MIX.MENU');
    turn(0,1,.18);
  }
  tap(0);
  assert.deepEqual(heading(),mix,'OCT- did not return to MIXER');
  assert.equal(x.fm1_cpu1_fault(),0);
  console.log('Physical panel key map in emulation: OP11, pair transport and all MIX.MENU return paths passed.');
  process.exit(0);
}
const idleLeds=lights();
assert(idleLeds.slice(0,14).every(n=>n>0),'Missing button backlight');
assert(idleLeds[8]>.04 && idleLeds[15]>.04,'HOME and INTRO should be bright');
assert(idleLeds[12]<.02 && idleLeds[13]<.02,'Unexpected PLAY or REC');
tap(34);
const soloLeds=lights();
assert(soloLeds[12]<.02 && soloLeds[34]>.04,'PLAY should stay dark for a melodic layer alone');
tap(34);assert(lights()[12]<.02,'PLAY remained bright after mute');
tap(17);
const sceneLeds=lights();
assert(sceneLeds[17]>.04 && sceneLeds[15]<.02,'Scene LED did not move');
tap(7);tap(7);assert(lights()[7]>.04,'GLO should remain bright in Advanced');
console.log('FM-1 button backlight, scene, layer, PLAY and GLO lights passed.');
boot();level(.3);tap(7);
assert(!hasInk(0xffa0) && !hasInk(0xf882),'GLO did not skip startup');
assert.notDeepEqual(box(0,238),initialHome,'GLO press was lost');
level(.4);tap(7);level(.6);
assert.deepEqual(box(0,238),initialHome,'Splash returned after GLO');
console.log('Animated boot, silent exit and early GLO input passed.');
// Compare all six rows. Scene variations use different base patterns, so
// copying XOR masks alone would fail to reproduce these cells.
changeSkin();
for (const skin of ['prisma', 'classic']) {
  if (skin === 'classic') changeSkin();
  tap(11); tap(14);
  const grid = () => area(48, 78, 182, 136);
  const intro = grid();
  seqTransfer(0);
  assert.deepEqual(grid(), intro, 'Copy left the sequencer or changed its source');
  tap(17);
  const groove = grid();
  assert.notDeepEqual(groove, intro);
  seqTransfer(1);
  assert.deepEqual(grid(), intro, skin + ' paste did not reproduce the drum pattern');
  capture(skin + '-pasted');
  tap(13);
  assert.deepEqual(grid(), groove, 'REC did not undo the entire paste');
  tap(3);
  assert.deepEqual(grid(), intro, 'SEL did not redo the paste');

  // One note, a rest and a tie. Auto cells remain inherited in variation 2.
  turn(5, 1);
  const notes = () => box(69, 141);
  const empty = notes();
  tap(14); tap(16); tap(16); tap(18); tap(18); tap(18);
  const melody = notes();
  assert.notDeepEqual(melody, empty);
  seqTransfer(0);
  turn(1, 1);
  assert.deepEqual(notes(), empty, 'Copy changed the destination variation');
  seqTransfer(1);
  assert.deepEqual(notes(), melody, 'Paste did not reproduce all melodic overrides');
  tap(13);
  assert.deepEqual(notes(), empty, 'REC did not undo the melodic paste');
  tap(3);
  assert.deepEqual(notes(), melody, 'SEL did not redo the melodic paste');
  boot(); level(2);
}
console.log('SEQ + OCT drum and melody transfers, undo and redo passed on both skins.');
const homeRows = sceneRows(), dry = mixer(), city0 = headerCity();
tap(2);
assert.deepEqual(sceneRows(), homeRows, 'FX changed the HOME list');
assert.notDeepEqual(mixer(), dry, 'FX did not replace the HOME controls');
capture('fx');
turn(2, 40, 0.9);
const fx = mixer();
tap(2);
const eqCards=mixer();
assert.notDeepEqual(eqCards,fx);
turn(2,2);
assert.notDeepEqual(mixer(),eqCards,'LO did not move');
const changedEq=mixer();
tap(8);
assert.deepEqual(mixer(),changedEq,'Switching to MAP lost the EQ bank');
const mapTitle=box(0,21);
tap(2);assert.deepEqual(mixer(),dry);level(.31);
tap(2);assert.deepEqual(mixer(),fx);
assert.deepEqual(box(0,21),mapTitle,'FX left MAP');
level(.31); // Keep the next FX press outside the TOOLS double-tap window.
tap(2);tap(8);
assert.deepEqual(mixer(),changedEq,'Switching to MIXER lost the EQ bank');
const mixTitle=box(0,21);
tap(2);level(.31);tap(2);assert.deepEqual(box(0,21),mixTitle,'FX left MIXER');
level(.31);
tap(2);level(.31);tap(2);tap(8);
assert.deepEqual(mixer(), dry, 'MIX was not restored');
tap(8);
assert.notDeepEqual(sceneRows(), homeRows, 'Stage Map did not open');
assert.deepEqual(mixer(), dry, 'Stage Map lost the control cards');
capture('stage');
tap(8);
assert.notDeepEqual(sceneRows(),homeRows,'MIXER did not open');
capture('mixer');
tap(8);
detail();
const edit = box(60, 80);
capture('edit');
turn(2, -4);
assert.notDeepEqual(box(60, 80), edit, 'EDIT did not apply the layer control');
shortEdit();

tap(7);
const global = box(46, 185);
capture('glo');
turn(0, 2);
assert.notDeepEqual(box(46,185), global, 'SELECT did not change the GLO row');
const highlighted = area(124,102,104,19);
turn(1, 1);
assert.notDeepEqual(area(124,102,104,19), highlighted, 'ALGORITHM did not change the GLO setting');
turn(1,-1); // Restore the city palette before checking the drum meter.
assert.deepEqual(area(124,102,104,19), highlighted);
tap(7);

tap(3);
const root = box(110, 75);
capture('scl');
turn(0, 1);
assert.notDeepEqual(box(110,75), root, 'SCL did not update the displayed scale');
tap(3);

tap(11);
capture('seq');
const kick = pixel(50, 84), hat = pixel(50, 107);
turn(0, 1);
tap(14);
assert.equal(pixel(50, 84), kick, 'Editing HAT changed the kick');
assert.notEqual(pixel(50, 107), hat, 'HAT was not edited');
const editedHat = pixel(50, 107);
tap(11);

tap(9);
const save = box(52, 135);
capture('save');
tap(1);
assert.notDeepEqual(box(52,135), save, 'Confirmation did not open');
capture('confirm');
tap(0);
assert.deepEqual(box(52,135), save, 'Confirmation was not cancelled');
const revision = x.fm1_flash_revision();
tap(1);
tap(1);
level(2);
assert.equal(x.fm1_flash_busy(), 0);
assert(x.fm1_flash_revision() > revision, 'SAVE did not write to flash');
assert.deepEqual(box(52,135), save, 'SAVE stayed on the writing screen');
let restore = flashPair(x);
latestSave(restore, 'MGR7');
boot();
assert.equal(x.fm1_flash_restore(copy(restore), restore.length), 0);
level(2);
tap(11);
assert.equal(pixel(50, 107), editedHat, 'HAT edit was not restored');
tap(2);
assert.deepEqual(mixer(), fx, 'FX was not restored');

turn(6, 1);
assert.notDeepEqual(headerCity(), city0, 'PRESETS did not switch cities');
detail();
const original = box(205, 23);
shortEdit();
x.fm1_key(6, 1);
level(0.24);
turn(6, 1);
x.fm1_key(6, 0);
level(0.2);
detail();
assert.notDeepEqual(box(205, 23), original, 'EDIT footer did not show the source');
shortEdit();

tap(12);
assert(level(0.5) > 0.001, 'PLAY produced no audio');
const initialMeter=area(171,47,55,6);
let meterLit=false;
for(let frame=0;frame<32&&!meterLit;frame++){
  level(.05);
  meterLit=area(171,47,55,6).some((pixel,i)=>pixel!==initialMeter[i]);
}
assert(meterLit,'DRUMS meter inactive for 1.6 seconds');
tap(39);
level(1.5);
assert(level(0.3) < 0.0001, 'ALL LAYERS did not silence playback');
tap(39);
assert(level(0.5) > 0.001, 'ALL LAYERS did not restore playback');
console.log('FM-1 timed DMA display checks passed for HOME, FX, Stage Map, EDIT, GLO, SCL, SEQ, SAVE A/B and PLAY.');
if(process.env.MDMA_STAGE_SMOKE)process.exit(0);


tap(34); // HOME selects LEAD. ALGORITHM changes the selected EDIT row.
detail();
turn(0,3);
const free = box(171,32);
turn(1,1);
const sync = box(171,32);
capture("lead-sync");
assert.notDeepEqual(sync,free,'GHOST RATE/SYNC did not update the display');
tap(9);
tap(1);
const beforeLeadSave=x.fm1_flash_revision();
tap(1);
// Let the playing voices decay before the flash service can erase a sector.
for(let i=0;i<60 && x.fm1_flash_revision()===beforeLeadSave;i++)level(.2);
assert(x.fm1_flash_revision()>beforeLeadSave,'No write after waiting for silence');
level(.8);
capture("save-lead");
restore = flashPair(x);
latestSave(restore, 'MGR7');
boot();
assert.equal(x.fm1_flash_restore(copy(restore), restore.length), 0);
level(2);
tap(34);
detail();
turn(0,3);
capture("lead-reload");
assert(box(171, 32).every((value, index) => value === sync[index]),
  'GHOST RATE/SYNC was not restored after restart');
console.log('GHOST RATE/SYNC updated and restored on the emulated FM-1.');

tap(8); // Leave the layer editor.
tap(2);tap(2);turn(0,1);tap(1); // TOOLS → Sound.
const hold = area(110,54,108,61);
turn(1, 1);
assert.notDeepEqual(area(110,54,108,61), hold, 'BASS MODE did not switch to ALIEN');
tap(7);
turn(0, 4); // Global → Generate City.
const beforeCreate = headerCity();
tap(1);
tap(0);
assert.deepEqual(headerCity(), beforeCreate, 'Cancelling generation changed the city');
const names = new Set();
for (let i = 0; i < 5; ++i) {
  tap(1);
  tap(1);
  const identity = Array.from(headerCity()).join(',');
  assert(!names.has(identity), 'Duplicate city recipe');
  names.add(identity);
  tap(7);
}
// Let the GLO shortcut window expire before returning to the instrument.
level(.4);tap(7);
assert.equal(lights()[7]<.02,true,'GLO stayed open after a separate tap');
const generatedCity = headerCity();
tap(9);
tap(1);
tap(1);
level(2);
restore = flashPair(x);
const {payload} = latestSave(restore, 'MGR7');
// For city 7 of 8, all six leading bytes are nonzero and in the first literal run.
assert(payload[4] >= 5 && payload[4] < 128);
assert.deepEqual(payload.subarray(5, 11), Buffer.from('MGR6\x07\x08'), 'Eight-city record was not saved');
boot();
assert.equal(x.fm1_flash_restore(copy(restore), restore.length), 0);
level(2);
assert.deepEqual(headerCity(), generatedCity, 'SAVE did not restore the generated city');
tap(7);
turn(0, 4);
tap(1);
const limit = box(82, 104);
tap(1);
assert.notDeepEqual(box(82, 104), limit, 'City limit notice did not close');
tap(0);
turn(0, 1);
tap(1);
tap(1);
assert.deepEqual(headerCity(), city0, 'Deleting the city did not return to Búzios');
tap(7);
turn(0, 1);
turn(1, 1);
tap(1);
tap(1);
assert.deepEqual(headerCity(), city0, 'Factory reset did not select Búzios');
console.log('GLO checks passed for ALIEN, city generation, cancellation, capacity, deletion and reset.');

for (const key of [24, 27, 29, 31, 34, 36]) {
  tap(key);
  const layerHeader = box(4, 18);
  x.fm1_key(6, 1);
  level(0.22);tap(2);
  x.fm1_key(6, 0);
  level(0.2);
  assert.notDeepEqual(box(4, 18), layerHeader, 'EDIT did not open after a longer button press');
  shortEdit();
}
console.log('EDIT opens on the selected layer for all six layers.');

boot();level(2);
tap(8);tap(8);
const strips=box(58,143);
tap(3);turn(0,-1);tap(1);
assert.notDeepEqual(box(58,143),strips,'Mixer menu did not open calibration');
const zeroCounts=box(102,98);turn(2,4);
assert.notDeepEqual(box(102,98),zeroCounts,'Calibration did not count detents');
tap(13);tap(8);tap(11);
const initialStep=pixel(50,84);
x.fm1_key(14,1);level(.4);const neutralShape=box(218,18);turn(2,2);
assert.notDeepEqual(box(218,18),neutralShape,'VEL did not change on the held step');
x.fm1_key(14,0);level(.25);assert.equal(pixel(50,84),initialStep,'Holding the step toggled the hit');
turn(2,1);const draftReady=box(219,18);turn(3,1);assert.notDeepEqual(box(219,18),draftReady,'Draft preview did not start');
turn(4,1);assert.notDeepEqual(box(219,18),draftReady,'Draft remained active after applying');
console.log('Calibration, held-step editing, generation, preview and apply checks passed.');

boot();level(1.8);
tap(27);tap(39);level(1.3);tap(10);
assert(level(.3)<.0001,'Opening ARP resumed the muted arrangement');
const arpLayer=area(74,24,52,12),arpTempo=area(168,2,64,17);
tap(1);assert.notDeepEqual(area(74,24,52,12),arpLayer);
tap(0);assert.deepEqual(area(74,24,52,12),arpLayer);
assert.deepEqual(area(168,2,64,17),arpTempo);
const emptyFooter=box(204,30);
turn(1,-2);assert.notDeepEqual(box(204,30),emptyFooter);
level(2.8);assert.deepEqual(box(204,30),emptyFooter,'Stale drum fill setting');
tap(7);turn(0,-2);tap(1);
const noLearn=box(43,193);
tap(1);level(2.8);assert.notDeepEqual(box(43,193),noLearn,'MIDI learning prompt vanished');
tap(4);level(2.8);assert.deepEqual(box(43,193),noLearn,'Stale MIDI assignment');
tap(8);tap(10);
for(const direct of [false,true]){
  if(direct)tap(3);
  x.fm1_key(14,1);x.fm1_key(18,1);
  assert(level(.65)>.001,'LIST all-off silenced ARP or direct play');
  x.fm1_key(14,0);x.fm1_key(18,0);level(.35);
  assert(level(.3)<.0001,'ARP left the mix open after release');
}
tap(10);tap(39);assert(level(.5)>.001,'LIST recall was lost after ARP');
boot();level(1.8);
tap(10);
assert(level(.35)<.0001,'ARP activated a layer');
x.fm1_key(14,1);x.fm1_key(18,1);
assert(level(.55)>.001,'ARP did not play a held chord on entry');
tap(3);level(2);
assert(level(.4)<.001,'Disabling ARP left a sounding note');
x.fm1_key(14,0);x.fm1_key(18,0);level(.25);
shortEdit();
const editLayer=()=>area(75,25,48,10);
const bassEditTitle=editLayer();
const tempo=area(175,2,57,17);
tap(1);
const ambEditTitle=editLayer();
assert.notDeepEqual(ambEditTitle,bassEditTitle,'OCT+ did not advance from BASS to AMB');
assert.deepEqual(tempo,area(175,2,57,17),'OCT+ changed BPM in EDIT');
tap(0);assert.deepEqual(editLayer(),bassEditTitle);
tap(0);assert.notDeepEqual(editLayer(),ambEditTitle);
shortEdit();tap(9);
const allScope=box(52,122);
turn(1,1);assert.notDeepEqual(box(52,122),allScope,'SAVE did not show CURRENT CITY');
turn(1,-1);assert.deepEqual(box(52,122),allScope,'SAVE did not return to ALL CITIES');
console.log('ARP, OCT navigation in EDIT and SAVE scope checks passed.');

boot();level(2);
const homeTitle=box(0,21);
detail(false);
assert.notDeepEqual(box(0,21),homeTitle,'EDIT did not open the parameters');
shortEdit();
assert.deepEqual(box(0,21),homeTitle,'Second EDIT press did not return to HOME');

// Run identical gestures through the real panel scanner and the audio ISR.
boot();level(2);changeSkin();tap(24);
for(const skin of ['prisma','classic']){
  const header=area(8,3,128,19);
  capture(skin+'-list');
  assert(level(.6)>.001,'Drum layer did not play');
  tap(11);
  for(const id of [24,27,29,31,34,36])tap(id);
  level(1.8);
  assert(level(.4)<.0001,skin+' leaked a voice with every lane muted');
  x.fm1_key(5,1);level(.1);tap(24);x.fm1_key(5,0);level(.2);
  assert(level(.8)>.001,'Kick solo failed');
  tap(27);capture(skin+'-drums');
  for(const id of [29,31,34,36])tap(id); // restore the remaining muted drum lanes
  tap(11);
  assert.deepEqual(area(8,3,128,19),header);
  tap(10);tap(22);capture(skin+'-manual-peak');tap(15);tap(10);
  tap(13);
  assert.deepEqual(area(8,3,128,19),header,'A short REC switched skins');
  x.fm1_key(13,1);level(.75);x.fm1_key(13,0);level(.22);
  assert.deepEqual(area(8,3,128,19),header,'Holding REC still switched skins');
  changeSkin();
  assert.notDeepEqual(area(8,3,128,19),header,'GLO SKIN did not change the skin');
}
console.log('Prisma and Classic passed live skin changes, mute, solo, custom subsets and restore all.');

// Use the same menu tour and compare the readouts across display skins.
const readings = new Map();
for (const skin of ['prisma', 'classic']) {
  boot(); level(1.8);changeSkin();
  if (skin==='classic') changeSkin();
  const shot = name => capture(skin+'-'+name);
  const reading = (name,left,top,width,height) => {
    const pixels = area(left,top,width,height);
    // Compare the white glyphs, independent of each skin's background.
    const glyphs = Uint8Array.from(pixels, p=>p===0xffff?1:0);
    assert(glyphs.some(Boolean),name+' is empty');
    if(skin==='prisma')readings.set(name,glyphs);
    else assert.deepEqual(glyphs,readings.get(name),name+' differs across skins');
  };
  shot('home');
  const list=box(0,238);
  x.fm1_key(7,1);level(.28);
  assert.deepEqual(box(0,238),list,'Help opened before 500 ms');
  level(.4);
  assert.notDeepEqual(box(0,238),list,'LIST help missing');
  x.fm1_key(7,0);level(.25);
  assert.deepEqual(box(0,238),list,'Help release failed to restore LIST');
  tap(2);level(.32);shot('fx');
  const cardHasDigits=()=>area(41,225,19,8).some(p=>p===0xffff);
  assert.equal(cardHasDigits(),skin==='classic',skin+' FX value style');
  tap(2);level(.32);shot('eq');
  assert.equal(cardHasDigits(),skin==='classic',skin+' EQ value style');
  tap(2);tap(8);shot('map');
  tap(27);level(.3);tap(3);level(.26);shot('static');
  const fixedMap=box(55,150);
  assert(level(.62)>.001,'Static MAP stopped the audio');
  assert.deepEqual(box(55,150),fixedMap,'Static MAP moved');
  turn(3,18,.6);
  assert.notDeepEqual(box(55,150),fixedMap,'Static MAP ignored manual pan');
  const panned=box(55,150);
  tap(3);level(.61);assert.notDeepEqual(box(55,150),panned,'Motion did not resume');
  x.fm1_key(13,1);level(.52);turn(2,2);turn(0,2);turn(6,3);
  assert(level(.26)>.001,'MAP hold interrupted playback');
  shot('motion');x.fm1_key(13,0);level(.42);shot('motion-map');
  // With the X axis on reverb, the dots all start near the left edge.
  // The selected label has two continuous borders in the bank's ink.
  // Even the shortest label spans 26 pixels. A dot is at most 23 wide.
  const labelInk=area(212,45,20,7).find(Boolean);
  assert(labelInk,'Missing MAP bank label');
  let run=0,borders=0;
  for(const colour of box(55,151)){
    run=colour===labelInk?run+1:0;
    if(run===24)borders++;
  }
  assert.equal(borders,2,skin+' MAP labels obscured the selected layer');
  tap(13);level(.4);shot('motion-scope');
  tap(27);boot();level(1.8);if(skin==='classic')changeSkin();tap(8);
  tap(8);shot('mixer');tap(12);level(.38);shot('levels');tap(12);level(.3);tap(3);turn(0,-1);tap(1);turn(2,4);shot('calibration');tap(13);tap(8);
  detail();shot('edit');
  for(let k=0;k<4;k++)reading('K'+(k+1),188,50+42*k,38,16);
  const before = area(188,50,38,16);
  turn(2,3);level(1.5);
  assert.notDeepEqual(before,area(188,50,38,16),'EDIT value disappeared or failed to change');
  reading('Edited K1',188,50,38,16);
  shortEdit();tap(3);shot('scale');tap(3);
  tap(7);shot('global');
  const top=box(40,168);
  const rail=()=>area(235,40,3,168);
  const start=rail();
  for(let row=0;row<18;row++){
    if(row)turn(0,1,.18);
    assert(!box(210,5).some(Boolean),skin+' GLOBAL row touches footer '+row);
    assert(box(221,10).some(p=>p>0x8000),skin+' missing hint '+row);
    // The first title always belongs to the visible group. The others
    // precede group boundaries, never a separate selectable row.
    const first=Math.min(12,Math.max(0,row-2));
    const groups=[1,3,4,7,8,14,16];
    const headings=1+groups.filter(i=>i>first && i<first+6).length;
    const heading=Math.min(14,Math.floor(42/headings));
    let y=40;
    for(let i=first;i<first+6;i++){
      if(i===first || groups.includes(i)){
        assert(area(10,y+3,95,9).some(Boolean),skin+' missing title above row '+i);
        y+=heading;
      }
      assert(area(14,y+4,96,10).some(Boolean),skin+' missing setting '+i);
      y+=21;
    }
    assert(y<=208 && !box(y,215-y).some(Boolean),skin+' settings extend past viewport');
    if(row===5)shot('scroll');
    if(row===17){
      const settings=box(40,168);
      tap(1);shot('advanced');
      const wireless=box(40,168);assert.notDeepEqual(wireless,settings);
      turn(0,1);shot('advanced-wifi');
      assert.notDeepEqual(box(40,168),wireless);
      tap(0);assert.deepEqual(box(40,168),settings);
    }
    if(row===7){
      const on=box(40,168);turn(1,1);shot('record-monitor');
      assert.notDeepEqual(box(40,168),on,'Record monitor did not change');
      turn(1,-1);assert.deepEqual(box(40,168),on);
    }
    if(row===10){
      assert.notDeepEqual(rail(),start);
      assert.notDeepEqual(box(40,168),top);
    }
  }
  turn(0,1);
  assert.deepEqual(rail(),start);
  assert.deepEqual(box(40,168),top);
  turn(0,1);
  const skinRow=box(40,168);
  turn(1,1);assert.notDeepEqual(box(40,168),skinRow,'GLO skin switch failed');
  turn(1,-1);assert.deepEqual(box(40,168),skinRow);
  turn(0,-1);tap(7);
  tap(9);shot('save');tap(1);shot('confirm');
  const dialog=box(82,104);
  x.fm1_key(7,1);level(.7);x.fm1_key(7,0);level(.2);
  assert.deepEqual(box(82,104),dialog,'GLO dismissed the SAVE confirmation');
  tap(0);tap(8);
  tap(11);shot('sequence');turn(5,1);
  const automatic=box(69,141);
  tap(14);tap(18);tap(21);tap(21);shot('melody');
  assert.notDeepEqual(box(69,141),automatic,'Melodic steps did not change');
  tap(11);
  tap(10);shot('performance');
  const playPrompt=box(45,50);
  const keys=()=>area(10,70,221,24);
  const idleKeys=keys();
  x.fm1_key(14,1);x.fm1_key(18,1);level(.32);
  assert.notDeepEqual(keys(),idleKeys,'ARP keys stayed dark');
  const heldKeys=keys();
  shot('playing');
  let moving=false;
  for(let i=0;i<10&&!moving;i++){
    level(.05);
    moving=keys().some((pixel,j)=>pixel!==heldKeys[j]);
  }
  assert(moving,'Static ARP playhead');
  x.fm1_key(14,0);x.fm1_key(18,0);level(.35);
  assert.deepEqual(box(45,50),playPrompt,'ARP activity persisted after release');
  x.fm1_key(7,1);level(.75);shot('help');
  assert.notDeepEqual(box(45,50),playPrompt,'Hold GLO to open help');
  x.fm1_key(7,0);level(.35);
  assert.deepEqual(box(45,50),playPrompt,'Help changed page on release');
  tap(3);shot('direct');
  assert.notDeepEqual(box(45,50),playPrompt,'SEL did not disable ARP');
  tap(10);tap(10);
  assert.deepEqual(box(45,50),playPrompt,'ARP did not reopen ready to play');
  tap(8);tap(8);tap(8);tap(13);
  const footer=box(215,20);
  tap(3);
  assert.deepEqual(box(215,20),footer,'SEL unexpectedly stored a snapshot');
  tap(1);
  assert.notDeepEqual(box(215,20),footer,'No snapshot feedback');
  level(2);
  assert.deepEqual(box(215,20),footer,'Stale snapshot feedback');
}
console.log('Both display skins passed the menu tour and persistent value checks.');
// The selector keeps the active tool intact until REC is released.
for(const skin of ['prisma','classic']){
  boot();level(1.5);
  if(skin==='classic')changeSkin();
  detail();tap(13);
  for(const tool of ['Matrix','Contour','Tuning','Mutes','Scope']){
    if(tool==='Scope'){
      const title=area(8,4,124,16),meter=()=>Array.from(area(10,216,60,8)).join(',');
      const strips=new Set();
      const first=meter();
      for(let i=0;i<8;i++){
        strips.add(meter());
        turn(0,1,.2);
      }
      assert.equal(strips.size,8,'Scope meters did not follow all eight strips');
      assert.equal(meter(),first,'Scope did not wrap after Sample');
      assert.deepEqual(area(8,4,124,16),title,'Meter selection changed Scope');
      tap(13);
      continue;
    }
    const before=box(0,38),layer=area(74,24,43,12);
    assert(layer.some(Boolean),tool+' missing layer');
    tap(1);
    assert.notDeepEqual(area(74,24,43,12),layer,tool+' layer label did not follow OCT+');
    assert.notDeepEqual(box(0,38),before,tool+' did not change layer');
    tap(0);
    assert.deepEqual(box(0,38),before,tool+' did not restore layer and tempo');
    tap(13);
  }
  tap(8);tap(8);tap(13);
  const scopeTitle=box(0,20);
  x.fm1_key(13,1);level(.48);turn(0,-2);capture(skin+'-tools');
  x.fm1_key(13,0);level(.32);const tuning=box(0,20);
  assert.notDeepEqual(scopeTitle,tuning);
  tap(13);tap(13);
  assert.deepEqual(box(0,20),scopeTitle,'REC picker failed to jump to Tuning');
  tap(8);const normalHeader=box(0,38);
  tap(9);tap(1);tap(1);level(2);
  const automatic=box(157,18);
  turn(1,1);tap(1);tap(1);level(2);
  capture(skin+'-paused');
  assert.notDeepEqual(box(157,18),automatic,'SAVE did not explain manual mode');
  tap(8);assert.deepEqual(box(0,38),normalHeader,'Save status leaked into LIST');
  tap(9);tap(1);tap(1);level(2);
  assert.deepEqual(box(157,18),automatic,'SAVE ALL failed to restore autosave');
}
console.log('Quick tool selection and autosave pause status passed.');
// A fresh device starts in PROJECT. Checking the counters must leave that
// mode alone, and only a confirmed save may commit the first MGR7 slot.
const systemTitles={};
for(const skin of ['prisma','classic']){
  boot();level(1.7);
  if(skin==='classic')changeSkin();
  tap(7);turn(0,3);tap(1);level(.55);
  const version=box(46,12),mode=box(148,32),writes=x.fm1_flash_revision();
  systemTitles[skin]=area(8,4,126,18);
  capture(skin+'-system-test');
  turn(0,1);level(.55);
  assert.notDeepEqual(box(148,32),mode);
  capture(skin+'-system-details');
  turn(3,1);tap(3);level(.55);
  assert.deepEqual(box(46,12),version,'SEL left the system page');
  assert.deepEqual(box(148,32),mode,'A diagnostics knob changed the save mode');
  turn(3,1);level(.55);
  assert.deepEqual(box(148,32),mode,'Knob 2 changed the default project mode');
  tap(9);tap(1);tap(0);level(.4);
  assert.equal(x.fm1_flash_revision(),writes,'Review or cancellation wrote to flash');
  tap(1);tap(1);level(2);
  assert.equal(x.fm1_flash_busy(),0);
  assert.equal(latestSave(flashPair(x),'MGR7').sequence,1,'Expected the first project save');
}
console.log('System meters, read-only diagnostics, cancellation and first MGR7 save passed.');

// Matrix, envelope, tuning, groups, scope and diagnostics on the real panel.
boot();level(1.5);tap(12);detail();tap(13);
turn(2,1);turn(3,2);turn(4,24);
let diagnostics,systemTitle;
const titles=[];
for(const name of ['matrix','contour','tuning','groups','scope','studio','live','system']){
  if(name==='system'){tap(7);turn(0,3);tap(1)}
  if(name==='tuning')turn(2,-12);
  if(name==='groups')turn(2,1);
  level(.6);
  capture(name);
  if(name==='system'){diagnostics=box(46,12);systemTitle=area(8,4,126,18);}
  const title=box(0,21);
  for(const prev of titles)assert.notDeepEqual(title,prev,'duplicate '+name);
  titles.push(title);
  if(name==='scope'){
    const wave=box(48,76);
    assert(level(.38)>.0001);
    assert.notDeepEqual(box(48,76),wave,'static trace');
  }
  tap(13);
}
boot();
assert.equal(x.fm1_flash_restore(copy(restore),restore.length),0);
x.fm1_key(8,1);level(1.5);x.fm1_key(8,0);level(.4);
capture('safe');
// SAFE replaces the tempo label. The title and hardware identity stay fixed.
assert.deepEqual(box(46,12),diagnostics,'HOME boot did not reach diagnostics');
assert.deepEqual(area(8,4,126,18),systemTitle,"SAFE changed the SYSTEM title");
assert(area(147,6,32,14).some(p=>(p>>11)>24 && ((p>>5)&63)<30),'Missing SAFE badge');
const safeRevision=x.fm1_flash_revision();
tap(11);
assert.equal(pixel(50,107),hat,'Safe mode loaded the edited hat');
tap(9);tap(1);tap(1);
assert.equal(x.fm1_flash_revision(),safeRevision,'Safe mode modified a save');
console.log('Lab pages, audio trace and HOME boot passed.');

// Check the guide presets on both skins. Wait for the emulator to drain
// each large detent queue before moving to another Studio bank.
for(const skin of ['prisma','classic']){
  boot();level(2);if(skin==='classic')changeSkin();
  const shot=name=>capture(skin+'-'+name);
  detail();tap(13);
  for(let i=0;i<5;i++)tap(13);
  level(.5);shot('studio');
  const title=box(44,20);
  turn(0,12);turn(2,1);turn(4,86,1.4);turn(5,85,1.4);
  const phrase=box(44,20);
  assert.notDeepEqual(phrase,title,'missing Phrase page');
  shot('phrase');
  turn(0,1);turn(2,1);turn(3,72,1.4);turn(4,82,1.4);turn(5,88,1.4);
  assert.notDeepEqual(box(44,20),phrase,'missing Bass / Synth page');
  assert(Buffer.from(x.memory.buffer).includes(Buffer.from([1,0,86,85,1,72,82,88])),
    skin+' Studio banks 13 and 14 do not match the guide');
  shot('synth');
  turn(2,5);shot('city-bass');
  turn(0,-1);turn(2,4);shot('city-lead');
  assert(Buffer.from(x.memory.buffer).includes(Buffer.from([5,0,86,85,6,72,82,88])),
    skin+' City cycles are unavailable');
  tap(12);tap(13);level(.4);shot('live');
}
console.log('Both skins matched all eight Phrase and Bass / Synth controls.');

// Extra guide captures only when a destination is requested.
if(captureDir)for(const skin of ['prisma','classic']){
  boot();level(1.8);if(skin==='classic')changeSkin();
  const shot=name=>capture(skin+'-'+name);
  const help=name=>{x.fm1_key(7,1);level(.7);shot(name+'-help');x.fm1_key(7,0);level(.25)};
  help('list');tap(8);help('map');tap(8);help('mixer');tap(8);
  detail(); help('edit');
  for(const layer of ['bass','amb','pluck','lead','sparks','drums']){shot('edit-'+layer);tap(1)}
  shortEdit();tap(3);help('scale');tap(3);
  tap(7);help('global');turn(0,2);shot('palette');
  const original=headerCity();
  turn(1,2);shot('custom');
  assert.notDeepEqual(headerCity(),original,'Palette did not update the city');
  turn(6,1);turn(6,-1);
  turn(1,-2);assert.deepEqual(headerCity(),original,'AUTO did not restore the city palette');
  turn(0,4);shot('reset');tap(1);shot('review');tap(0);tap(8);
  tap(9);help('save');turn(0,1);shot('point');
  tap(1);tap(1);level(2);turn(1,1);shot('load');turn(1,1);shot('delete');tap(8);
  tap(11);help('sequence');
  for(const mode of ['shape','rules','locks']){
    x.fm1_key(14,1);level(.5);shot(mode);x.fm1_key(14,0);level(.25);tap(4);
  }
  turn(2,1);shot('draft');turn(3,1);shot('preview');turn(3,-1);
  turn(5,1);help('melody');turn(5,1);shot('drone');help('drone');tap(8);
  // RESET CITIES to MIDI LEARN, skipping DISPLAY and RECORD MONITOR.
  tap(7);turn(0,10);tap(1);tap(1);shot('learn');tap(4);shot('unassigned');tap(8);
  tap(10);turn(1,-2);shot('fill');tap(10);
  tap(8);tap(8);tap(13);tap(1);shot('snapshot');tap(8);
  tap(11);turn(5,-2);
  x.fm1_key(14,1);level(.36);turn(2,3);tap(4);turn(2,-35);turn(4,1);tap(4);turn(2,3);
  x.fm1_key(14,0);level(.2);shot('markers');tap(8);
  tap(12);detail();tap(13);turn(2,1);turn(3,2);turn(4,24);
  for(const name of ['matrix','contour','tuning','groups','scope','studio','live','system']){
    if(name==='system'){
      tap(7);turn(0,5);tap(1);level(.55);
      assert.deepEqual(area(8,4,126,18),systemTitles[skin],skin+' guide missed SYSTEM');
    }
    if(name==='tuning')turn(2,-12);
    if(name==='groups')turn(2,1);
    level(.5);
    if(name!=='studio' && name!=='live')shot(name);
    help(name);tap(13)
  }
}

// Capture both skins in the same session so the generated city is identical.
if(captureDir){
  boot();level(2);
  for(const name of ['ibiza','rio','generated']){
    if(name==='generated'){tap(7);turn(0,4);tap(1);tap(1);level(.3);}
    else turn(6,1);
    capture('prisma-'+name);changeSkin();capture('classic-'+name);changeSkin();capture('fractal-'+name);changeSkin();
  }
}

// Match the immediate 0.5.7 manual selection while the first bar still plays.
for(const skin of ['prisma','classic']){
  boot();level(1.5);if(skin==='classic')changeSkin();
  const title=()=>area(8,3,124,18);
  const intro=title();
  const colour=intro.find(Boolean);
  assert(colour);
  const seen=new Set();
  tap(12);
  for(const [i,key] of [[1,17],[3,22],[2,19],[0,15]]){
    x.fm1_key(key,1);level(.12);
    const label=title();
    assert(label.some(p=>p===colour),skin+' scene colour changed');
    assert(!seen.has(label.join()),skin+' scene '+i+' delayed');
    seen.add(label.join());
    if(!i)assert.deepEqual(label,intro);
    x.fm1_key(key,0);level(.06);
  }
}
console.log('Manual scene feedback passed on both skins within the first bar.');


// A pending city must survive navigation, leave the title alone and clear
// when cancelled or played. Use short taps to stay inside the first bar.
for(const skin of ['prisma','classic']){
  boot();level(1.8);if(skin==='classic')changeSkin();
  const destination=()=>area(8,24,121,13);
  const title=()=>area(8,4,126,18);
  tap(12);
  const original=destination(),before=title();
  turn(6,1,.14);
  const pending=destination();
  assert.notDeepEqual(pending,original,'Missing pending city');
  assert.deepEqual(title(),before,'Queue changed the title');
  capture(skin+'-next');
  for(const key of [8,8,11,10]){
    tap(key);
    assert.deepEqual(destination(),pending,'Missing NEXT on key '+key);
  }
  turn(6,-1,.12);
  assert.notDeepEqual(destination(),pending,'Cancelled city still visible');
  tap(8);level(1);
  assert.deepEqual(destination(),original,'Cancelled city took effect');
  turn(6,1,.15);
  assert.deepEqual(destination(),pending);
  shortEdit(false);tap(13);
  assert.deepEqual(destination(),pending,'Missing NEXT in Tools');
  level(2);
  assert.notDeepEqual(destination(),pending,'Stale NEXT after the bar');
  tap(8);
  assert.notDeepEqual(destination(),original,'Queued city failed to play');
}
console.log('City queue, cancellation and bar transition passed on both skins.');

// The same four momentary controls replace MIX, EFFECTS and EQUALIZER.
// Keep the backing track going through help, a full turn and release.
for(const skin of ['prisma','classic']){
  boot();level(1.8);if(skin==='classic')changeSkin();
  tap(12);
  let liveCards;
  for(const view of ['list','map','mixer']){
    if(view!=='list'){
      tap(8);tap(2);
      // A bank change updates the header before the bottom LCD DMA band.
      // Observe the fully rendered bank, not a composite of FX and MIX.
      level(.28);
    }
    const baseline=view==='list'?204:51;
    const pulse=()=>area(138,18,41,4);
    const bank=()=>area(176,baseline-6,56,7);
    const original=mixer(),label=bank(),beat=pulse();
    // Sample across more than one beat so a pending full MAP redraw
    // cannot make two snapshots of a moving pulse look identical.
    let moved=false;
    for(let i=0;i<4;i++){
      level(.2);
      if(pulse().some((p,n)=>p!==beat[n]))moved=true;
      assert.deepEqual(bank(),label,view+' beat overwrote the bank');
    }
    assert(moved,view+' beat is frozen');
    x.fm1_key(2,1);level(.62);
    const help=mixer();
    assert.notDeepEqual(help,original,view+' FX hold did not arm live controls');
    turn(2,-25,.2);
    assert.notDeepEqual(mixer(),help,'Turning a knob left FX hint on screen');
    assert.notDeepEqual(bank(),label,view+' LIVE MASTER FX label missing');
    for(const [encoder,delta] of [[3,25],[4,12],[5,8]]){
      const card=()=>area(8+56*(encoder-2),210,55,26),before=card();
      turn(encoder,delta,.18);
      assert.notDeepEqual(card(),before,view+' live knob '+(encoder-1)+' did not update');
    }
    if(view==='list')liveCards=mixer();
    else assert.deepEqual(mixer(),liveCards,view+' changed the live controls');
    capture(skin+'-gesture-'+view);
    assert(level(.35)>.001,'LIVE MASTER FX interrupted playback');
    x.fm1_key(2,0);level(.25);
    assert.deepEqual(bank(),label,view+' lost its bank on release');
    assert.deepEqual(mixer(),original,view+' kept a temporary edit');
  }
}
console.log('Beat, live controls and bank restore passed on LIST, MAP and MIXER in both skins.');

// Play through the new shortcuts on real hardware inputs, with the LED
// scanner, display DMA and audio clock all advancing together.
for(const skin of ['prisma','classic']){
  boot();level(1.8);if(skin==='classic')changeSkin();
  const shot=name=>capture(skin+'-live-'+name);
  const title=()=>area(8,3,125,17);
  const listTitle=title();
  const scenes=()=>area(8,40,222,17);
  const intro=scenes();
  tap(22);assert.notDeepEqual(title(),listTitle,'Missing scene in LIST title');
  assert.deepEqual(scenes(),intro,'Extra scene selector below title');tap(15);
  tap(12);shot('list');
  tap(13);tap(18);shot('take');tap(1);
  tap(8);tap(8);
  const dry=mixer(),mixTitle=title();
  x.fm1_key(14,1);level(.22);
  shortEdit();
  assert.deepEqual(title(),mixTitle,'EDIT left MIXER');
  const tone=mixer();assert.notDeepEqual(tone,dry);
  turn(2,8);assert.notDeepEqual(mixer(),tone);
  const changed=mixer();
  shot('tone');shortEdit();
  assert.deepEqual(mixer(),dry,'Sound edit moved a mix control');
  shortEdit();assert.deepEqual(mixer(),changed,'Sound bank lost the edit');
  assert(level(.28)>.001,'Sound editing silenced the groove');
  x.fm1_key(14,0);level(.2);shortEdit();
  tap(3);shot('menu');tap(1);shot('levels');tap(3);
  assert.deepEqual(title(),mixTitle,'SEL did not return to the mixer');
  tap(13);tap(1);shot('mix-a');tap(13);
  tap(8);editWith(5);shot('routes');tap(5);
  assert.deepEqual(title(),listTitle,'LFO did not return to LIST');
  editWith(4);shot('env');tap(3);shot('env-linked');tap(4);
  assert.deepEqual(title(),listTitle,'ENV did not return to LIST');
  tap(11);shot('seq');
  turn(2,1);shot('new');
  const pending=box(215,22);level(2.1);
  assert.deepEqual(box(215,22),pending,'Proposal disappeared before a decision');
  turn(3,1);shot('listen');turn(3,-1);level(2);
  seqTransfer(3);shot('groups');tap(3);
  tap(8);tap(10);const peak=box(202,35);tap(22);shot('peak');
  assert.deepEqual(box(202,35),peak,'ARP still displays scene changes');
  level(8);
  assert.deepEqual(box(202,35),peak,'ARP advanced away from the last manual scene');
  tap(7);turn(0,-2);tap(1);shot('midi');
  tap(8);tap(3);tap(13);shot('tuning');
}
console.log('Both skins passed live mixer, tone recall, manual ARP scene, rhythm and tool shortcuts.');

// A hold is a read-only overlay. Verify temporary controls, the shared
// banks and the two-bar preview through the same debounced input as FM-1.
for(const skin of ['prisma','classic']){
  boot();level(1.8);if(skin==='classic')changeSkin();
  const shot=name=>capture(skin+'-live-'+name);
  const title=()=>area(8,3,125,18);
  const tempo=()=>area(182,3,51,18);
  const list=title(),mix=mixer();
  x.fm1_key(7,1);level(.62);shot('help');
  turn(2,7);turn(0,2);x.fm1_key(7,0);level(.3);
  assert.deepEqual(title(),list);assert.deepEqual(mixer(),mix,'Help leaked a change');
  shortEdit();const sound=mixer();
  assert.notDeepEqual(sound,mix);assert.deepEqual(title(),list);shot('sound');
  tap(8);assert.deepEqual(mixer(),sound);shot('map-sound');
  tap(8);assert.deepEqual(mixer(),sound);shortEdit();assert.deepEqual(mixer(),mix);
  const bpm=tempo(),mixerTitle=title();
  tap(1);assert.notDeepEqual(tempo(),bpm,'OCT+ failed in MIXER');
  tap(0);assert.deepEqual(tempo(),bpm);shot('tempo');
  tap(3);const menuTitle=title();tap(1);
  assert.notDeepEqual(title(),menuTitle,'OCT+ did not open Levels');
  assert.deepEqual(tempo(),bpm,'OCT+ changed tempo in MIX MENU');
  tap(3);assert.deepEqual(title(),mixerTitle);
  tap(3);tap(0);assert.deepEqual(title(),mixerTitle,'OCT- did not leave MIX MENU');
  assert.deepEqual(tempo(),bpm,'OCT- changed tempo in MIX MENU');tap(8);
  tap(5);shot('lfo');turn(2,1);turn(3,2);turn(4,14);shot('mod');
  tap(5);assert.deepEqual(mixer(),mix);
  tap(4);shot('adsr');turn(3,10);tap(4);assert.deepEqual(mixer(),mix);
  x.fm1_key(2,1);level(.45);turn(0,6);shot('banks');
  x.fm1_key(2,0);level(.25);shot('color');
  assert.notDeepEqual(mixer(),mix);
  x.fm1_key(2,1);level(.1);turn(0,1);x.fm1_key(2,0);level(.25);shot('studio');
  tap(3);assert.deepEqual(title(),list,'Studio lost its source view');
  detail();tap(3);shot('detail-env');tap(4);shortEdit();assert.deepEqual(title(),list);
  x.fm1_key(6,1);level(.7);assert.deepEqual(title(),list);shot('armed');
  x.fm1_key(6,0);level(.3);
  tap(11);const saved=box(78,136);
  turn(2,1);turn(3,1,.18);shot('preview');
  assert(level(1)>.001,skin+' stopped LISTEN was silent');
  level(1.3);shot('second');level(3);
  assert(level(.45)<.0001,'LISTEN left playback running');shot('done');
  turn(3,-1);assert.deepEqual(box(78,136),saved,'Listening committed a draft');
  tap(8);assert.deepEqual(title(),list);
}
console.log('GLO help, bank routing, menu tempo and isolated two-bar preview passed in both skins.');

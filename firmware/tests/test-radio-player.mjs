/* SPDX-License-Identifier: GPL-3.0-only */
// Drive the actual embedded page's player with deterministic media callbacks.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';

const page = readFileSync(process.argv[2] || new URL('../hub/index.html', import.meta.url), 'utf8');
const start = page.indexOf('async function play(attempt=0){');
const end = page.indexOf("\n$('play').onclick", start);
assert(start >= 0 && end > start);
const play = page.slice(start, end);

async function session(cancel) {
  let acknowledge, node, played = 0, heads = 0;
  const title = new Promise(resolve => acknowledge = resolve);
  const pcm = [];
  const block = value => {
    const samples = new Float32Array(2048);
    samples[0] = value;
    node.onaudioprocess?.({inputBuffer:{getChannelData: channel =>
      channel ? samples.map(v => -v) : samples}});
  };
  const env = {
    generation:0, paired:true, busy:false, radioPaused:false, opening:null,
    file:{files:[{}]}, selected:() => 'impulse.wav',
    halt(){env.generation++}, say(){}, $:() => ({}), enableAudio:async () => {},
    setTimeout(){}, clearTimeout(){}, URL:{createObjectURL:() => 'blob:test'},
    Audio:class {play(){played++;block(1);return Promise.resolve()}},
    ctx:{
      createMediaElementSource(){return {connect(){}}},
      createScriptProcessor(){return node = {connect(){}}}
    },
    send(route, bytes){
      if(route === 'title'){heads++;return title}
      assert.equal(route, 'pcm');
      const data = new DataView(bytes);
      assert.equal(data.byteLength,8192);
      pcm.push([data.getInt16(0,true),data.getInt16(2,true)]);
      return Promise.resolve();
    }
  };
  const running = runInNewContext(play+'\nplay()', env);
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(heads,1,'missing title request');
  const playedBeforeTitle = played;
  if(cancel)env.halt();
  acknowledge();
  await running;
  if(!cancel)block(.5);
  return {playedBeforeTitle, played, pcm};
}

assert.deepEqual(await session(false), {
  playedBeforeTitle:0, played:1, pcm:[[32767,-32767],[16383,-16383]]
}, 'a delayed title response must not lose the first stereo block');
assert.deepEqual(await session(true), {playedBeforeTitle:0, played:0, pcm:[]},
  'cancel before title acknowledgment must not start playback');
console.log('Local radio attack and cancellation with a delayed title response passed.');

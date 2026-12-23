import assert from 'node:assert/strict';
import test from 'node:test';
import {createWindowMetrics} from './audio-window-metrics.mjs';
const l=new Float32Array([.25,-.5]),r=new Float32Array([-.25,.5]);
test('complete samples, counter wrap and percentiles',()=>{
  const m=createWindowMetrics(0xfffffffe);
  m.observe(0xffffffff,24,l,r);m.observe(0,48,l,r);m.observe(1,72,l,r);
  const out=m.finish(3);
  assert.equal(out.complete,true);assert.equal(out.p50Us,2);assert.equal(out.p99Us,3);assert.equal(out.pcm.frames,6);
  assert.notEqual(out.pcm.sha256L,out.pcm.sha256R);
});
test('multiple callbacks cannot report exact percentiles',()=>{
  const m=createWindowMetrics(10);m.observe(12,48,l,r);
  const out=m.finish(2);
  assert.equal(out.complete,false);assert.equal(out.p99Us,null);assert.equal(out.multiObservations,1);
});
test('zero observations do not count as callbacks',()=>{
  const m=createWindowMetrics(10);m.observe(10,0,l,r);m.observe(11,48,l,r);
  const out=m.finish(1);
  assert.equal(out.complete,true);assert.equal(out.zeroObservations,1);assert.equal(out.p99Us,2);
});
test('invalid high water is not a valid sample',()=>{
  const m=createWindowMetrics(10);m.observe(11,0,l,r);
  assert.equal(m.finish(1).p99Us,null);
});
test('PCM hash stable across chunking',()=>{
  const a=createWindowMetrics(0),b=createWindowMetrics(0);
  a.observe(1,24,l,r);
  b.observe(1,24,l.subarray(0,1),r.subarray(0,1));b.observe(2,24,l.subarray(1),r.subarray(1));
  assert.equal(a.finish(1).pcm.sha256L,b.finish(2).pcm.sha256L);
});

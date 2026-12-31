/* SPDX-License-Identifier: GPL-3.0-only */
const assert=require('node:assert/strict');
const {rms,drawMask,synthetic}=require('../../docs/visual-mask.js');
const {hubUrl}=require('../../docs/performance-cockpit.js');
assert.equal(rms(new Float32Array(0)),0);assert.equal(rms(Float32Array.of(1,-1)),1);
const wave=new Float32Array(1024);synthetic(wave,1);assert(rms(wave)>0&&rms(wave)<1);const copy=wave.slice();synthetic(wave,2);assert.notDeepEqual(wave,copy);
for(const mode of ['wave','prism'])for(const palette of ['prisma','fractal','classic']){
 let clears=0,strokes=0,coords=0;
 const ctx={clearRect(x,y,w,h){assert.deepEqual([x,y,w,h],[0,0,1280,720]);clears++},beginPath(){},moveTo(x,y){this.lineTo(x,y)},lineTo(x,y){assert(Number.isFinite(x)&&Number.isFinite(y));coords++},closePath(){},stroke(){assert.match(this.strokeStyle,/^#[0-9a-f]{6}$/);strokes++}};
 drawMask(ctx,1280,720,wave,mode,palette,.2);assert.equal(clears,1);assert.equal(strokes,3);assert(coords>100);assert.equal(ctx.globalAlpha,1);
}
for(const good of ['http://192.168.1.23:8080/','http://10.0.0.1/','http://172.16.0.5','http://169.254.0.1'])assert(hubUrl(good),good);
for(const bad of ['https://192.168.1.23/','http://example.com/','http://8.8.8.8/','http://127.0.0.1/','http://192.168.1.23/?code=123456','http://user:pass@192.168.1.23/','http://192.168.1.23/pcm','javascript:alert(1)'])assert.equal(hubUrl(bad),null,bad);
console.log('Synthetic renderer: 6 mode/palette combinations, RMS/time variation, transparent-clear call & finite geometry PASS; private HTTP Hub URL validation PASS');

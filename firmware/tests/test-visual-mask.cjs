/* SPDX-License-Identifier: GPL-3.0-only */
const assert=require('node:assert/strict');
const {rms,drawMask,synthetic,matteColor,reducedMotion,TakeBudget,TakeMarkers}=require('../../docs/visual-mask.js');
const {hubUrl}=require('../../docs/performance-cockpit.js');
assert.equal(rms(new Float32Array(0)),0);assert.equal(rms(Float32Array.of(1,-1)),1);
const wave=new Float32Array(1024);synthetic(wave,1);assert(rms(wave)>0&&rms(wave)<1);const copy=wave.slice();synthetic(wave,2);assert.notDeepEqual(wave,copy);
for(const mode of ['wave','prism','city','trails'])for(const palette of ['prisma','fractal','classic'])for(const reduced of [false,true]){
 let clears=0,strokes=0,coords=0;
 const ctx={clearRect(x,y,w,h){assert.deepEqual([x,y,w,h],[0,0,1280,720]);clears++},beginPath(){},moveTo(x,y){this.lineTo(x,y)},lineTo(x,y){assert(Number.isFinite(x)&&Number.isFinite(y));coords++},closePath(){},stroke(){assert.match(this.strokeStyle,/^#[0-9a-f]{6}$/);strokes++}};
 drawMask(ctx,1280,720,wave,mode,palette,.2,{reduced});assert.equal(clears,1);assert.equal(strokes,{wave:3,prism:3,city:24,trails:6}[mode]);assert(coords>100);assert.equal(ctx.globalAlpha,1);
}
for(const good of ['http://192.168.1.23:8080/','http://10.0.0.1/','http://172.16.0.5','http://169.254.0.1'])assert(hubUrl(good),good);
for(const bad of ['https://192.168.1.23/','http://example.com/','http://8.8.8.8/','http://127.0.0.1/','http://192.168.1.23/?code=123456','http://user:pass@192.168.1.23/','http://192.168.1.23/pcm','javascript:alert(1)'])assert.equal(hubUrl(bad),null,bad);
function trace(mode,phase,reduced){
 const paths=[];const ctx={clearRect(){},beginPath(){this.path=[]},moveTo(x,y){this.path.push(['M',x,y])},lineTo(x,y){this.path.push(['L',x,y])},closePath(){this.path.push(['Z'])},stroke(){paths.push([this.strokeStyle,this.globalAlpha,this.lineWidth,this.path])}};
 drawMask(ctx,1280,720,wave,mode,'prisma',phase,{reduced});return paths;
}
for(const mode of ['wave','prism','city','trails']){
 assert.deepEqual(trace(mode,.7,false),trace(mode,.7,false));
 assert.deepEqual(trace(mode,.7,true),trace(mode,2.2,true));
}
for(const mode of ['city','trails','prism'])assert.notDeepEqual(trace(mode,.7,false),trace(mode,2.2,false));
assert.notDeepEqual(trace('city',.7,false),trace('trails',.7,false));
assert.equal(rms(Float32Array.of(NaN,Infinity,0)),0);
assert.equal(matteColor('black'),'#000000');assert.equal(matteColor('white'),'#ffffff');assert.equal(matteColor('key'),'#00ff00');assert.equal(matteColor('unknown'),'#000000');
assert.equal(reducedMotion('auto',true),true);assert.equal(reducedMotion('auto',false),false);assert.equal(reducedMotion('reduced',false),true);assert.equal(reducedMotion('full',true),false);
const budget=new TakeBudget(100,1000,500);budget.add(200);assert.equal(budget.reason(1000),'');assert.equal(budget.reason(1100),'time limit');budget.add(300);assert.equal(budget.reason(101),'size limit');
const markers=new TakeMarkers(145.3);
for(const invalid of [145.2,Infinity,NaN])assert.equal(markers.add(invalid),null);
assert.deepEqual(markers.add(195.7),{ms:50,type:'marker',channel:'',a:'',b:'',detail:'Cue 1'});
assert.equal(markers.add(193),null);
for(let i=2;i<=256;i++)assert.equal(markers.add(200+i).detail,'Cue '+i);
assert(markers.full);assert.equal(markers.add(500),null);assert.equal(markers.events.length,256);
assert.equal(new TakeMarkers(500).add(500).detail,'Cue 1');
console.log('Manual cue bounds, take reset and elapsed time PASS');
console.log('Synthetic renderer: 24 mode/palette/motion combinations, RMS/time variation, transparent-clear call & finite geometry PASS; matte, reduced motion and take guard PASS; private HTTP Hub URL validation PASS');

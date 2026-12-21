// Exercise the real CLI with deterministic stereo blocks, without an emulator.
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {mkdtempSync, rmSync, writeFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {fileURLToPath} from 'node:url';

const dir=mkdtempSync(join(tmpdir(),'mdma-exact-'));
try {
  const image=join(dir,'fm1_web.wasm');
  writeFileSync(image,Buffer.from('0061736d01000000','hex'));
  writeFileSync(join(dir,'jit.js'),`
    export function jitImports(){}
    let take=0;
    WebAssembly.instantiate=async()=>{
      const candidate=++take%2===0;
      const samples=new Float32Array(256);
      let inject=false;
      return {exports:{
        memory:samples,fm1_alloc:()=>0,fm1_boot_fwsc:()=>0,
        fm1_jit(){},fm1_ahead(){},fm1_lcd_timed(){},fm1_halted:()=>false,
        fm1_out_l:()=>0,fm1_out_r:()=>512,
        fm1_key(key,down){
          inject=candidate && key===Number(process.env.TEST_KEY) && down===1;
        },
        fm1_render(){
          samples.fill(0.125);
          if(inject)samples[128+7]=0.25;
          inject=false;
          return 128;
        }
      }};
    };
  `);
  function run(key,mode='exact'){
    const cli=fileURLToPath(new URL('./compare-audio.mjs',import.meta.url));
    const result=spawnSync(process.execPath,[cli,dir,image,image,'',mode],{
      encoding:'utf8',env:{...process.env,TEST_KEY:String(key)}
    });
    const rows=result.stdout.trim().split('\n').map(line=>JSON.parse(line)).filter(row=>row.frames);
    assert.equal(rows.length,2,result.stderr);
    return {rows,status:result.status,error:result.stderr};
  }
  const play=run(12);
  assert.equal(play.status,1,'Missed a single right-channel sample after PLAY');
  assert.deepEqual(play.rows.map(row=>row.firstChangedFrame),[7,7]);
  assert.match(play.error,/frame 7, channel R/);
  const lane=run(36);
  assert.equal(lane.status,1);
  assert.deepEqual(lane.rows.map(row=>row.firstChangedFrame),[null,4*84*128+7]);
  const clean=run(0);
  assert.equal(clean.status,0,clean.error);
  assert.deepEqual(clean.rows.map(row=>row.frames),[363520,406528]);
  const baseline=run(12,'baseline');
  assert.equal(baseline.status,0,baseline.error);
  assert.deepEqual(baseline.rows.map(row=>row.frames),[352768,352768]);
} finally {
  rmSync(dir,{recursive:true,force:true});
}

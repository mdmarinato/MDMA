// Offline diagnostic only. Never manufacture percentiles from an ISR high-water mark.
import {createHash} from 'node:crypto';

export function createWindowMetrics(initialBlock, ticksPerUs=24) {
  let previous=initialBlock>>>0, observed=0, exact=0, zero=0, multi=0, invalid=0;
  const samples=[];
  const hashL=createHash('sha256'),hashR=createHash('sha256');
  let frames=0,peakAbsL=0,peakAbsR=0,nearFullScale=0;
  return {
    observe(block,ticks,l,r) {
      const delta=(block-previous)>>>0;
      previous=block>>>0;
      observed+=delta;
      if(delta===0)zero++;
      else if(delta!==1)multi++;
      else if(!Number.isSafeInteger(ticks)||ticks<=0)invalid++;
      else {exact++;samples.push(ticks);}
      if(l.length!==r.length)throw Error('PCM channel length mismatch');
      // Hash the actual Float32 bytes per channel, in stream order, before
      // the next WASM rendering call can overwrite the views.
      hashL.update(new Uint8Array(l.buffer,l.byteOffset,l.byteLength));
      hashR.update(new Uint8Array(r.buffer,r.byteOffset,r.byteLength));
      for(let i=0;i<l.length;i++){
        const a=Math.abs(l[i]),b=Math.abs(r[i]);
        if(!Number.isFinite(a)||!Number.isFinite(b))throw Error('Non-finite PCM');
        peakAbsL=Math.max(peakAbsL,a);peakAbsR=Math.max(peakAbsR,b);
        nearFullScale+=Number(a>=32767/32768)+Number(b>=32767/32768);
      }
      frames+=l.length;
      return delta;
    },
    finish(totalBlocks) {
      const complete=observed===totalBlocks&&exact===totalBlocks&&totalBlocks>0&&!multi&&!invalid;
      const sorted=complete?samples.sort((a,b)=>a-b):[];
      const q=p=>complete?sorted[Math.ceil(p*sorted.length)-1]/ticksPerUs:null;
      return {kind:'emulator-isr-service-time',complete,observedBlocks:observed,
        exactBlocks:exact,zeroObservations:zero,multiObservations:multi,invalidObservations:invalid,
        p50Us:q(.5),p95Us:q(.95),p99Us:q(.99),maxUs:q(1),
        pcm:{format:'wasm-float32-channel-by-channel',frames,sha256L:hashL.digest('hex'),sha256R:hashR.digest('hex'),
          peakAbsL,peakAbsR,nearFullScaleSamples:nearFullScale}};
    }
  };
}

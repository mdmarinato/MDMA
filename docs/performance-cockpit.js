/* SPDX-License-Identifier: GPL-3.0-only */
(function(){
'use strict';
function hubUrl(input){
  let u;try{u=new URL(input);}catch{return null;}
  if(u.protocol!=='http:'||u.username||u.password||u.search||u.hash||u.pathname!=='/')return null;
  // Require a displayed private IPv4 address, not an arbitrary Internet URL or credentials.
  const n=u.hostname.split('.').map(Number);
  if(n.length!==4||n.some(x=>!Number.isInteger(x)||x<0||x>255))return null;
  if(!(n[0]===10||(n[0]===172&&n[1]>=16&&n[1]<=31)||(n[0]===192&&n[1]===168)||(n[0]===169&&n[1]===254)))return null;
  return u.href;
}
if(typeof module!=='undefined'&&module.exports){module.exports={hubUrl};return;}
const visualButton=document.getElementById('visual-mode'),visualPanel=document.getElementById('visual-panel'),visualFrame=document.getElementById('visual-frame');
visualButton.addEventListener('click',()=>{if(!visualFrame.getAttribute('src'))visualFrame.src='visual-mask.html';visualPanel.hidden=false;visualButton.setAttribute('aria-expanded','true');visualPanel.scrollIntoView({block:'start'});});
document.getElementById('hub-form').addEventListener('submit',e=>{
  e.preventDefault();const url=hubUrl(document.getElementById('hub-address').value),status=document.getElementById('hub-status');
  if(!url){status.textContent='Use the full temporary private IPv4 HTTP address displayed by the FM-1, with its port if shown. Enter the pairing code in the instrument Hub itself.';return;}
  // Native link navigation: intentional click opens the verified local HTTP address.
  const a=document.createElement('a');a.href=url;a.target='_blank';a.rel='noopener noreferrer';document.body.append(a);a.click();a.remove();
  status.textContent='Hub navigation requested in a new tab. Pair there using the code shown by the FM-1.';
});
})();

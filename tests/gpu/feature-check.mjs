// Dependency-free session lifecycle checks. These fakes never submit GPU work.
import assert from 'node:assert/strict';
const elements = {};
const gl={getExtension:()=>null,getParameter:()=> 'masked',isContextLost:()=>false,
  getContextAttributes:()=>({antialias:false})};
globalThis.document={
  createElement:()=>({getContext:()=>gl}),
  getElementById:id=>elements[id]??={value:''}
};
globalThis.isSecureContext=true;
const deny=async()=>{ throw new DOMException('Denied','NotAllowedError'); };
const nav={xr:{isSessionSupported:async()=>true,requestSession:deny}};
Object.defineProperty(globalThis,'navigator',{value:Object.assign(nav,{userAgent:'test'}),configurable:true});
globalThis.location={search:'?reportTo=192.168.68.85:8898',href:''};
await import("./check.js");
// The send button opens the drop page's /meter with the report after "#".
assert.equal(elements.sendbox.hidden,false);
elements.send.onclick();
assert.ok(location.href.startsWith('http://192.168.68.85:8898/meter#'));
assert.ok(decodeURIComponent(location.href.split('#')[1]).includes('"trials"'));
const result=()=>JSON.parse(elements.report.value);
await elements.check.onclick();
assert.equal(result().webgpu.state,'API unavailable');
assert.equal(elements.binding.hidden,true);
assert.equal(elements.start.disabled,false);
await elements.start.onclick();
assert.equal(result().trials[0].error,'NotAllowedError');
assert.equal(result().trials[0].completed,false);
assert.equal(elements.check.disabled,false);
nav.gpu={requestAdapter:async()=>null};
globalThis.XRGPUBinding=class {};
await elements.check.onclick();
assert.equal(result().webgpu.state,'no adapter');
assert.equal(elements.binding.hidden,false);
await elements.binding.onclick();
assert.equal(result().immersiveWebGPU.error,'NotAllowedError');
assert.equal(result().immersiveWebGPU.submitted,0);
assert.equal(elements.start.disabled,false);
let ended=0;
nav.xr.requestSession=async(mode,options)=>{
  assert.equal(mode,'immersive-vr');
  assert.deepEqual(options.requiredFeatures,['webgpu']);
  return {addEventListener(){},async end(){++ended;}};
};
await elements.binding.onclick();
assert.equal(ended,1);
assert.equal(result().immersiveWebGPU.stage,'adapter');
assert.equal(result().immersiveWebGPU.error,'NotSupportedError');
assert.equal(elements.start.disabled,false);
console.log('PASS unavailable API, masked renderer, denied sessions and missing adapter');
gl.makeXRCompatible=async()=>{};
nav.xr.requestSession=async()=>({addEventListener(){},async end(){++ended;}});
elements.mode.value='multiview';
await elements.start.onclick();
await Promise.resolve();
assert.equal(ended,2);
assert.equal(result().trials.at(-1).error,'OVR_multiview2 unavailable');
assert.equal(result().trials.at(-1).completed,false);
assert.equal(elements.start.disabled,false);
console.log('PASS missing multiview extension ends session and restores controls');

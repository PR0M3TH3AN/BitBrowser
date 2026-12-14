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
Object.defineProperty(globalThis,'navigator',{value:nav,configurable:true});
await import("./check.js");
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

import assert from 'node:assert/strict';
import {score, visit} from './control.mjs';
const path = 'angle-gles';
const rows = (ms = [3000,2800,2800,3000]) => ms.map((gpuMs,i) => ({
  backendPath:path, copyTrial:i===1 || i===2, gpuMHz:640, seconds:19,
  width:1680,height:1760,samples:4,route:'base',resolve:'inPlace',foveation:0,
  readings:Array.from({length:19}, () => ({gpuMs, gpuMHz:640}))
}));
assert.equal(score(rows(),path).decision,'copy candidate');
for (const input of [[3000,2800,2801,3000],[3070,2800,2800,2930],
                     [3000,2799,3000,3000],[3000,2790,2890,3090]]) {
  assert.equal(score(rows(input),path).decision,'inconclusive');
}
for (const bad of [{copyTrial:false},{backendPath:'angle-vulkan'}, {width:1440},
                   {gpuMHz:null},{samples:2},{foveation:3},{readings:[]}]){
  const r = rows();
  Object.assign(r[1],bad);
  assert.equal(score(r,path).decision,'inconclusive');
}
const r = rows();
r[1].readings[4].gpuMHz = 599;
assert.equal(score(r,path).decision,'inconclusive');
let calls = [];
globalThis.nswp = {can:k=>k==='gpuTime',gpuTime:async (n,b)=>{
  assert.equal(n,20);
  calls.push(b);
  return rows()[calls.length-1];
}};
assert.equal((await visit(path,()=>true)).decision,'copy candidate');
assert.deepEqual(calls,[false,true,true,false]);
calls = [];
assert.equal((await visit(path,()=>calls.length<2)).decision,'inconclusive');
assert.equal(calls.length,2);
calls = [];
assert.equal((await visit('angle-vulkan',()=>true)).decision,'inconclusive');
assert.equal(calls.length,1);
console.log('PASS Control order, invalidation, clocks, spreads and threshold');

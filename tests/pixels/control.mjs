// Import only on the existing authorized top-level test page. The host owns
// the stationary view and invalidates it on motion, pause or settings changes.
// No upload or storage. Each call is independent, including the two Bs.
const order = [false, true, true, false];
const spread = (x, y) => 2 * Math.abs(x-y) / (x+y);
const median = ns => {
  const s = [...ns].sort((x,y) => x-y);
  return (s[Math.floor((s.length-1)/2)] + s[Math.floor(s.length/2)]) / 2;
};

export function score(rows, path) {
  const reject = reason => ({decision: 'inconclusive', reason, rows});
  if (!['angle-gles', 'angle-vulkan'].includes(path) || rows.length !== 4)
    return reject('missing backend or blocks');
  const ms = [];
  const clock = rows[0]?.gpuMHz;
  for (const [i,r] of rows.entries()) {
    if (!r || r.backendPath !== path || r.copyTrial !== order[i] ||
        r.width !== 1680 || r.height !== 1760 || r.samples !== 4 ||
        r.route !== 'base' || r.resolve !== 'inPlace' || r.foveation !== 0) return reject('wrong route or setting');
    if (!Number.isInteger(clock) || clock <= 0 || r.gpuMHz !== clock ||
        !Array.isArray(r.readings) || r.readings.length < 16 ||
        r.readings.length !== r.seconds || r.seconds > 20)
      return reject('missing or mismatched readings');
    // Let the flag travel with the pose. Ignore the first two seconds and
    // the last second before measuring the median at a single clock.
    const kept = r.readings.slice(2,-1);
    if (kept.some(t => !t || t.gpuMHz !== clock ||
        !Number.isInteger(t.gpuMs) || t.gpuMs <= 0))
      return reject('clock drift or missing GPU time');
    ms.push(median(kept.map(t => t.gpuMs)));
  }
  const [a,b,c,d] = ms;
  const spreads = [spread(a,d), spread(b,c)];
  const noise = Math.abs(a-d) + Math.abs(b-c);
  const smaller = Math.min(a-b,d-c);
  const clean = spreads.every(v => v < .03);
  const decision = clean && smaller >= 200 && smaller > noise ?
    'copy candidate' : 'inconclusive';
  return {decision, rows, clock, spreads, ms: ms.map(x => x/100),
    deltas: [(a-b)/100,(d-c)/100]};
}

export async function visit(path, stillValid) {
  const api = globalThis.nswp;
  if (!['angle-gles', 'angle-vulkan'].includes(path) ||
      !api?.can?.('gpuTime') || !stillValid()) throw Error('Control not ready');
  const rows = [];
  // A rejected or stalled request never advances to another block.
  const end = performance.now() + 135000;
  let watchdog;
  try {
    for (const trial of order) {
      if (!stillValid() || performance.now() >= end) break;
      const r = await Promise.race([
        api.gpuTime(20,trial),
        new Promise(resolve => { watchdog = setTimeout(() => resolve(null), 31000); })
      ]).finally(() => clearTimeout(watchdog));
      if (!r || !stillValid() || performance.now() >= end) break;
      rows.push(r);
      if (r.backendPath !== path || r.copyTrial !== trial) break;
    }
  } catch {
    return {decision:'inconclusive', reason:'reading failed', rows};
  }
  return score(rows,path);
}

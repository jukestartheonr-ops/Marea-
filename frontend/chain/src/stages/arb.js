/* Stage 2 — turn the reclaimed object into arbitrary read/write. */
module.exports = async function arb(ctx) {
  if (!ctx.prim.arb) throw new Error('arb: no primitive');
  const core = globalThis.__marea_arb;
  const p = await core.build(ctx.prim.arb);

  ctx.prim.read64  = (addr) => p.read(addr);
  ctx.prim.write64 = (addr, v) => p.write(addr, v);
  ctx.prim.readBuf = (addr, len) => p.read(addr, len);
  ctx.log('arb: read/write up');
};

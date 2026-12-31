/* Stage 3 — native kernel R/W from arbitrary R/W. */
module.exports = async function krw(ctx) {
  const k = globalThis.__marea_krw;
  const r = await k.install(ctx.prim, ctx.offsets.kernel);

  if (!r || !r.kread) throw Object.assign(new Error('P12FD_UCRED_MISMATCH'),
                                          { code: 'P12FD_UCRED_MISMATCH' });

  ctx.prim.kread  = r.kread;
  ctx.prim.kwrite = r.kwrite;

  await k.jailbreak();
  ctx.log('krw: kernel read/write + ucred');
};

/* Stage 1 — FontRanges UAF. Builds the dangling Range and shapes it into
 * a stable read/write primitive. Heavy lifting is vendored from ElNino under
 * third_party/elnino/ and driven through boot.fast.min.js. */
module.exports = async function fontranges(ctx) {
  ctx.log('fontranges: allocating ranges');

  const FR = globalThis.__marea_fr;
  if (!FR) throw Object.assign(new Error('P12FD_NO_OBSERVER'), { code: 'P12FD_NO_OBSERVER' });

  const { frShift, frCount } = ctx.offsets.webkit;
  FR.configure({ shift: frShift, count: frCount, yield: 10 });

  await FR.spray();
  await new Promise((r) => setTimeout(r, 10));

  const prim = await FR.reclaim();
  if (!prim) throw Object.assign(new Error('P12FD_PIPE_FP_BAD'), { code: 'P12FD_PIPE_FP_BAD' });

  ctx.prim.arb = prim;
  ctx.log('fontranges: reclaim ok');
};

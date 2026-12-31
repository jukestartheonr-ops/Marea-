/* Stage 4 — hand the local queue payload to the already-listening loader. */
module.exports = async function handoff(ctx) {
  const uri = ctx.handoffUri;
  const url = `http://127.0.0.1:9021/?uri=${encodeURIComponent(uri)}`;

  for (let i = 0; i < 60; i++) {
    try {
      const r = await fetch(url, { mode: 'no-cors' });
      void r;
      ctx.log(`handoff: sent after ${i * 50} ms`);
      return;
    } catch {
      await new Promise((r) => setTimeout(r, 50));
    }
  }
  throw new Error('handoff: loader never accepted');
};

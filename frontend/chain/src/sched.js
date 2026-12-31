/* Stage graph. Every stage is fetched at once; execution honours `needs` only. */
export const STAGES = [
  { id: 'fontranges', src: 'src/stages/fontranges.js', needs: [],      retry: 3 },
  { id: 'arb',        src: 'src/stages/arb.js',        needs: ['fontranges'] },
  { id: 'krw',        src: 'src/stages/krw.js',        needs: ['arb'],  retry: 2 },
  { id: 'handoff',    src: 'src/stages/handoff.js',    needs: ['krw'],  retry: 1 },
];

/* The three failures that actually show up on retries. They're transient. */
const RETRYABLE = new Set([
  'P12FD_PIPE_FP_BAD',
  'P12FD_UCRED_MISMATCH',
  'P12FD_NO_OBSERVER',
  'FW_UNSUPPORTED',
]);

const src = new Map();
const fn = new Map();

export const prefetch = () => Promise.all(
  STAGES.map(async (s) => {
    const r = await fetch(s.src, { cache: 'force-cache' });
    if (!r.ok) throw new Error(`prefetch ${s.id} ${r.status}`);
    src.set(s.id, await r.text());
  }),
);

/* Compile once, up front, off the critical path. */
export const compile = () => {
  for (const [id, code] of src) {
    fn.set(id, new Function('marea', `${code}\n//# sourceURL=marea/${id}.js`));
  }
};

export async function execute(ctx) {
  for (const s of STAGES) {
    let tries = 0;
    for (;;) {
      try {
        await fn.get(s.id)(ctx);
        ctx.done.add(s.id);
        break;
      } catch (e) {
        const code = String(e?.code || e?.message);
        if (++tries > (s.retry ?? 0) || !RETRYABLE.has(code)) throw e;
        ctx.log(`stage ${s.id} retry ${tries} (${code})`, 'bad');
        /* 40/80/120 ms — stays inside the same heap state instead of a cold reboot */
        await new Promise((r) => setTimeout(r, 40 * tries));
      }
    }
  }
}

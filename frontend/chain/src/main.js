import { log, step, progress, status } from './log.js';
import { detect, tableFor } from './offsets.js';
import { prefetch, compile, execute, STAGES } from './sched.js';

const ctx = {
  done: new Set(),
  log,
  offsets: null,
  fw: null,
  prim: {},          /* primitives handed between stages */
  handoffUri: 'file:/data/marea/queue.elf',
};

const P12FD = (code) => Object.assign(new Error(code), { code });

async function main() {
  status('detecting');
  ctx.fw = detect();
  if (!ctx.fw) { status('unknown fw', 'bad'); return log('firmware not in UA', 'bad'); }

  document.getElementById('fw').textContent = `firmware ${ctx.fw}`;
  ctx.offsets = tableFor(ctx.fw);
  if (ctx.offsets.verify) log(`offsets for ${ctx.fw} are unverified in this build`, 'bad');

  log('prefetching stages');
  await prefetch();
  log('stages cached');
  compile();
  progress(10);

  status('running', 'ok');

  /* loader first: it must be listening before krw returns */
  const warm = fetch('http://127.0.0.1:9021/?ping=1', { mode: 'no-cors' }).catch(() => {});
  void warm;

  await execute(ctx);

  progress(100);
  status('jailbroken', 'ok');
  log(`handoff -> ${ctx.handoffUri}`);
}

async function run() {
  document.querySelectorAll('#steps li').forEach((li) => li.classList.remove('run', 'ok', 'bad'));
  progress(0);
  try {
    await main();
  } catch (e) {
    status('failed', 'bad');
    log(String(e?.message || e), 'bad');
    if (String(e?.code || '').startsWith('P12FD')) {
      log('transient — power-cycle and launch again, do not retry in-place');
    }
  }
}

document.getElementById('again').onclick = run;
document.addEventListener('DOMContentLoaded', () => {
  STAGES.forEach((s) => step(s.id, null));
  run();
});

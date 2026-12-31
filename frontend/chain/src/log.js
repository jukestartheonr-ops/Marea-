const el = document.getElementById('log');
const badge = document.getElementById('badge');
const bar = document.querySelector('#bar i');

let lines = 0;

export function log(msg, kind = 'info') {
  const t = (performance.now() / 1000).toFixed(2).padStart(6, '0');
  el.textContent += `[${t}] ${kind === 'bad' ? '!! ' : ''}${msg}\n`;
  el.scrollTop = el.scrollHeight;
  if (++lines > 500) { el.textContent = el.textContent.split('\n').slice(-400).join('\n'); }
  console.log('[marea]', msg);
}

export function step(id, state) {
  const li = document.querySelector(`#steps li[data-s="${id}"]`);
  if (!li) return;
  li.classList.remove('run', 'ok', 'bad');
  if (state) li.classList.add(state);
}

export function progress(pct) { bar.style.width = `${pct}%`; }

export function status(text, kind = 'idle') {
  badge.textContent = text;
  badge.style.color = kind === 'bad' ? 'var(--bad)' : kind === 'ok' ? 'var(--ok)' : 'var(--dim)';
}

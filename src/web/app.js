const $ = (s) => document.querySelector(s);
const list = $('#list');
let items = [];
let dragging = null;

async function api(path, opts) {
  const r = await fetch(path, opts);
  if (!r.ok) throw new Error(`${path} ${r.status}`);
  return r.headers.get('content-type')?.includes('json') ? r.json() : r.text();
}

function row(p, i) {
  const li = document.createElement('li');
  li.draggable = true;
  li.dataset.i = i;
  li.innerHTML = `
    <span class="grip">::</span>
    <div class="name">
      <strong>${p.name}</strong>
      <span>${(p.size / 1024).toFixed(0)} KiB · ${p.sha256.slice(0, 12) || 'unhashed'}</span>
    </div>
    <input class="delay" type="number" min="0" step="100" value="0" title="delay before send, ms">
    <button class="send one">send</button>`;
  li.querySelector('.one').onclick = () => sendOne(p.name);
  li.ondragstart = () => { dragging = li; li.classList.add('drag'); };
  li.ondragend = () => li.classList.remove('drag');
  li.ondragover = (e) => e.preventDefault();
  li.ondrop = () => {
    if (!dragging || dragging === li) return;
    const from = +dragging.dataset.i, to = +li.dataset.i;
    const [m] = items.splice(from, 1);
    items.splice(to, 0, m);
    render();
  };
  return li;
}

function render() {
  const f = ($('#filter').value || '').toLowerCase();
  list.replaceChildren(...items.filter(p => p.name.toLowerCase().includes(f)).map(row));
  $('#ov-sum').textContent = `${items.length} payloads staged · loopback only`;
}

async function load() {
  const d = await api('/api/payloads');
  items = d.payloads;
  render();
}

async function sendOne(name) {
  $('#state').textContent = 'sending';
  await api(`/api/queue/send?one=${encodeURIComponent(name)}`, { method: 'POST' });
  $('#state').textContent = 'idle';
}

$('#filter').oninput = render;
$('#send').onclick = async () => {
  $('#state').textContent = 'sending';
  const r = await api('/api/queue/send', { method: 'POST' });
  $('#state').textContent = `sent ${r.sent}`;
};
$('#save').onclick = async () => {
  await api('/api/queue/save', { method: 'POST' });
  $('#state').textContent = 'saved';
};
$('#install').onclick = () => $('#file').click();
$('#file').onchange = async (e) => {
  const f = e.target.files[0];
  if (!f) return;
  await api(`/api/payloads/upload?name=${encodeURIComponent(f.name)}`,
            { method: 'POST', body: f });
  e.target.value = '';
  load();
};

document.querySelectorAll('#tabs button').forEach((b) => {
  b.onclick = () => {
    document.querySelectorAll('#tabs button').forEach((x) => x.classList.remove('on'));
    b.classList.add('on');
    document.querySelectorAll('main section').forEach((s) => (s.hidden = true));
    $('#p-' + b.dataset.t).hidden = false;
  };
});

const es = new EventSource('/api/logs');
es.onmessage = (m) => {
  const lines = ($('#logs').textContent + m.data + '\n').split('\n').slice(-400);
  $('#logs').textContent = lines.join('\n');
  $('#tail').textContent = lines.slice(-3).join('\n');
};

load();

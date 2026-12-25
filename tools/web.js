// Only the Blood module ships with the player. Fetch the original four parts
// from their pinned source and verify each one before decoding any of them.
const files = /* game files */;
const loading = $('#loading');
const restart = $('#restart');
restart.disabled = true;
$('#grey').disabled = $('#blue').disabled = true;
const controller = new AbortController();
const timer = setTimeout(() => controller.abort(), 45000);

async function verify(data, size, expected, name) {
  const raw = await crypto.subtle.digest('SHA-256', data);
  const hex = Array.from(new Uint8Array(raw), b => b.toString(16).padStart(2, '0')).join('');
  if (data.byteLength !== size || hex !== expected) throw Error('Unexpected ' + name);
  return data;
}
async function get(base, [name, size, hash]) {
  for (let attempt = 0; ; attempt++) {
    controller.signal.throwIfAborted();
    const response = await fetch(base + name, {
      credentials: 'omit', referrerPolicy: 'no-referrer', signal: controller.signal,
      cache: attempt ? 'reload' : 'default'
    });
    if (response.ok) return verify(new Uint8Array(await response.arrayBuffer()), size, hash, name);
    if (attempt === 2 || ![408, 500, 502, 503, 504].includes(response.status)) {
      throw Error('Could not load ' + name);
    }
    await response.body?.cancel();
    await new Promise(resolve => setTimeout(resolve, attempt ? 1200 : 400));
  }
}
async function launch() {
  if (!globalThis.DecompressionStream || !crypto.subtle) {
    loading.textContent = 'Open the game over HTTPS in a current version of Chrome, Firefox or Safari.';
    return;
  }
  const [moduleBytes, ...parts] = await Promise.all([
    get('', files.module), ...files.parts.map(part => get(files.base, part))
  ]);
  loading.textContent = 'Preparing the table…';
  const compressed = parts.pop();
  const stream = new Blob([compressed]).stream().pipeThrough(new DecompressionStream('deflate'));
  parts.push(await new Response(stream).arrayBuffer());
  const assets = new Uint8Array(await new Blob(parts).arrayBuffer());
  await verify(assets, files.bank.bytes, files.bank.sha256, 'asset bank');
  run(moduleBytes, assets);
  document.documentElement.dataset.ready = 'true';
  loading.hidden = true;
  restart.disabled = $('#grey').disabled = $('#blue').disabled = false;
}
launch().catch(error => {
  controller.abort();
  console.error(error);
  loading.textContent = 'The game could not load or verify all its files. Check your connection and access to GitHub, then try again.';
  restart.textContent = 'Retry';
  restart.disabled = false;
  restart.onclick = () => location.reload();
}).finally(() => clearTimeout(timer));

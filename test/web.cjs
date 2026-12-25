// Test the actual generated player and its asset integrity checks. No browser,
// network, hardware or speaker access. Run with Node 22 or newer.
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const {webcrypto} = require('node:crypto');
const [site, input] = process.argv.slice(2);
assert(site && input, 'Pass the staged site and the verified upstream input directory');
assert.deepEqual(fs.readdirSync(site).sort(), ['index.html', 'notices.txt', 'trainer.wasm']);
const html = fs.readFileSync(path.join(site, 'index.html'), 'utf8');
assert(!html.includes('@@') && html.includes('Artwork and sound credits'));
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
const lock = require('../release.lock.json');
const origin = 'https://raw.githubusercontent.com/xberenguer/blackjack-trainer/' + lock.upstream.commit + '/';
const files = ['trainer.wasm', 'assets/fonts.bin', 'assets/sprites.bin', 'assets/audio.bin', 'src/reference_studies_data.bin'];
const data = new Map(files.map((f, i) => [i ? origin + f : f, fs.readFileSync(path.join(i ? input : site, f))]));

async function check(failure, failuresBeforeSuccess=0) {
  const dom = {};
  const seen = [];
  const messages = [];
  let now = 1000, frames = 0, reloads = 0;
  const seeds = [6001, 10, 0, 6001, 10, 0];
  const canvas = {
    createImageData: (w,h) => ({data: new Uint8ClampedArray(w*h*4)}),
    putImageData(img) {assert.equal(img.data.length, 240*135*4); assert(img.data.some(Boolean)); frames++;}
  };
  const elements = {
    documentElement: {dataset:{}},
    querySelector(q) {
      return dom[q] ??= {style:{},classList:{add(){},remove(){},toggle(){}},getContext:()=>canvas};
    }
  };
  const sandbox = {
    document:elements, window:{}, location:{reload(){reloads++;}},
    crypto: {subtle:webcrypto.subtle,getRandomValues(a){a[0]=seeds.shift();return a;}},
    performance:{now:()=>now}, requestAnimationFrame(){}, console:{error:e=>messages.push(e)},
    setTimeout, clearTimeout, AbortController, Blob, Response, DecompressionStream,
    fetch:async (url, opts)=>{
      assert.equal(opts.credentials,'omit');
      assert(data.has(url), url);
      seen.push(url);
      if (failure==='offline') throw Error('offline');
      if (url.endsWith('sprites.bin')) {
        const attempt = seen.filter(f=>f===url).length - 1;
        if (failure==='missing') return new Response(null,{status:404});
        if (attempt < failuresBeforeSuccess || failure==='unavailable') {
          return new Response(null,{status:503});
        }
        if (attempt) assert.equal(opts.cache,'reload');
      }
      const content=Buffer.from(data.get(url));
      if (failure && url.endsWith(failure)) content[0]^=1;
      return new Response(content);
    }
  };
  await vm.runInNewContext(script, sandbox);
  assert.equal(seen.length,5+(failure==='unavailable'?2:failuresBeforeSuccess));
  if (failure) {
    assert.equal(frames,0);
    assert.equal(messages.length,1);
    assert.equal(dom['#blue'].disabled,true);
    assert.match(dom['#loading'].textContent,/try again/);
    assert.equal(dom['#restart'].textContent,'Retry');
    dom['#restart'].onclick();
    assert.equal(reloads,1);
    return;
  }
  assert.deepEqual(messages,[]);
  assert.equal(frames,1);
  assert.equal(dom['#blue'].disabled,false);
  assert.equal(elements.documentElement.dataset.ready,'true');
  assert.match(dom['#guide'].textContent,/cut/);
  dom['#blue'].onclick({detail:0});
  assert.match(dom['#guide'].textContent,/deals/);
  now+=200;
  sandbox.window.onkeydown({code:'ArrowRight'});
  sandbox.window.onkeyup({code:'ArrowRight'});
  assert.match(dom['#guide'].textContent,/hits/);
  dom['#restart'].onclick();
  assert.match(dom['#guide'].textContent,/cut/);
  assert(frames>=4);
}
(async()=>{
  await check();
  await check(null,2);
  for (const failure of ['offline', 'unavailable', 'missing', ...files]) await check(failure);
  console.log('PASS web startup, controls, deal, restart, temporary and persistent server errors, missing files, offline retry and five corrupt inputs');
})().catch(error=>{ console.error(error); process.exitCode=1; });

// Run the actual preview and WASM with a synthetic clock, no browser or audio.
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const build = process.argv[2] || process.env.BUILD;
assert(build, 'Pass the directory containing trainer.wasm and bank.bin');
const html = fs.readFileSync(path.join(__dirname, '../../tools/preview.html'), 'utf8');
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
const assets = {
  '@@WASM@@': fs.readFileSync(path.join(build, 'trainer.wasm'), 'latin1'),
  '@@BANK@@': fs.readFileSync(path.join(build, 'bank.bin'), 'latin1')
};
let now = 1000;
const element = {
  style: {}, classList: { add(){}, remove(){}, toggle(){} },
  getContext: () => ({createImageData: () => ({data:{set(){}}}), putImageData(){}})
};
const random = [];
const statusLine = {};
const sandbox = {
  window: {}, document: {querySelector: selector => selector === '#status' ? statusLine : element},
  crypto: {getRandomValues: x => {x[0] = random.shift(); return x;}},
  performance: {now: () => now}, requestAnimationFrame(){},
  atob: token => assets[token]
};
function seed() {random.push(6001, 10, 0);}
seed();
vm.runInNewContext(script + '\nglobalThis.stateArray=s;', sandbox);
const {stateArray:s, press, release, loop} = sandbox;
function tap(i) {press(i); release(i);}
function split() {
  seed();
  sandbox.init();
  tap(1);
  now += 200;
  tap(1);
  for (let i = 0; i < 65; i++) {now += 10; loop(now);}
  press(0);
  now += 850;
  release(0);
  now += 200;
  tap(0);
  now += 200;
  tap(1);
  assert.deepEqual([s[4096], s[15], s[16], s[4170]], [28, 2, 0, 1]);
}
for (const key of [0, 1]) {
  for (const hold of [false, true]) {
    split();
    now += hold ? 50 : 600;
    press(key);
    now += hold ? 850 : 300;
    if (hold) loop(now);
    release(key);
    assert.deepEqual([s[4096], s[4102], s[16], s[4170], s[13]], [28, 0, 0, 0, 6]);
    now += 150;
    tap(1);
    assert.equal(s[16], 1);
  }
}
split();
now += 900;
press(1);
now += 100;
release(1);
assert.equal(s[16], 1, 'A new press at the boundary belongs to the next decision');
console.log('PASS preview split release, hold and fresh press at 900 ms');

// Exercise the shipped preview's study loop with the default custom settings.
// A pause must preserve the in-flight session. A restart discards its samples.
const [progress, completed, published, full, paused] = [20498, 20499, 20517, 20519, 20523];
function tick() {
  now += 10;
  loop(now);
  assert.equal(statusLine.textContent || '', '');
}
function openStudy() {
  seed();
  sandbox.init();
  assert.deepEqual([s[progress],s[completed],s[published],s[full]], [0,0,0,0]);
  tap(1);
  press(0);
  now += 850;
  release(0);
  for (const row of [3,5,0,4,0]) {
    for (let i = 0; i < row; i++) tap(0);
    tap(1);
  }
  tick();
  assert.deepEqual([s[progress],s[full]], [1,1]);
}
openStudy();
for (let i=0; i<50000 && s[published]<16; i++) tick();
assert.equal(s[published],16);
tap(0);
tap(1);
tick();
assert.equal(s[paused],1);
const stopped = s[completed];
for (let i=0; i<500; i++) tick();
assert.equal(s[completed],stopped);
tap(0);
tap(1);
tick();
assert.equal(s[paused],0);
for (let i=0; i<100000 && s[progress]===1; i++) tick();
assert.deepEqual([s[progress],s[completed],s[published]], [2,128,128]);
openStudy();
assert.equal(s[published],0);
console.log('PASS preview study publication, pause, resume, completion and fresh start');

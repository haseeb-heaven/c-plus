/*
 * Click-to-play demos gallery tests.
 *
 * Run from the repository root:
 *   node website/tests/demos.test.mjs
 *
 * Covers the static page, the generated demo manifest (every entry resolves to
 * real files and every in-browser entry maps to a playground example that
 * contains the exact source), and the click handler that opens the playground.
 */
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import { fileURLToPath } from 'node:url';

const testsDir = path.dirname(fileURLToPath(import.meta.url));
const websiteDir = path.resolve(testsDir, '..');
const repoRoot = path.resolve(websiteDir, '..');
const demosDir = path.join(websiteDir, 'demos');

const tests = [];
let passed = 0;

function test(name, fn) {
  tests.push({ name, fn });
}

function read(relativePath) {
  return fs.readFileSync(path.join(websiteDir, relativePath), 'utf8');
}

function loadScript(relativePath, sandbox) {
  vm.createContext(sandbox);
  vm.runInContext(read(relativePath), sandbox, { filename: relativePath });
  return sandbox;
}

function loadDemos() {
  const sandbox = { window: {}, console };
  sandbox.window.window = sandbox.window;
  loadScript('demos/demos.js', sandbox);
  return sandbox.window.CPLUS_DEMOS;
}

function loadPlaygroundExamples() {
  const sandbox = { window: {}, console };
  sandbox.window.window = sandbox.window;
  loadScript('playground/examples.js', sandbox);
  return sandbox.window.CPLUS_EXAMPLES;
}

function loadGalleryApp() {
  const sandbox = { window: { location: { href: '' } }, console };
  sandbox.window.window = sandbox.window;
  loadScript('demos/demos.js', sandbox);
  loadScript('demos/app.js', sandbox);
  return sandbox.window;
}

// ---------- Page ----------

test('demos page exists and wires the gallery scripts', () => {
  const html = read('demos/index.html');
  assert.match(html, /id="gallery"/);
  assert.match(html, /id="demo-search"/);
  assert.match(html, /id="demo-filter"/);
  assert.match(html, /<script src="demos\.js"><\/script>/);
  assert.match(html, /<script src="app\.js"><\/script>/);
  assert.match(html, /rel="canonical" href="https:\/\/haseeb-heaven\.github\.io\/c-plus\/demos\/"/);
});

test('site pages link to the demos gallery', () => {
  assert.match(read('index.html'), /href="demos\/"/);
  assert.match(read('docs/index.html'), /href="\.\.\/demos\/"/);
  assert.match(read('playground/index.html'), /href="\.\.\/demos\/"/);
});

test('demos manifest covers every showcase category', () => {
  const demos = loadDemos();
  const categories = new Set(demos.map((demo) => demo.category));
  for (const required of ['Games', 'Olive 2D', 'Apps', 'Graphics demos', 'SafeLibs', 'C+ STL', 'Modern C ports']) {
    assert.ok(categories.has(required), 'missing category: ' + required);
  }
  assert.ok(!categories.has('Standard library'), 'Standard library demos must stay out of the gallery');
  const ids = new Set();
  for (const demo of demos) {
    assert.equal(typeof demo.id, 'string');
    assert.ok(demo.id.length > 0);
    assert.ok(!ids.has(demo.id), 'duplicate demo id: ' + demo.id);
    ids.add(demo.id);
    assert.ok(demo.name && demo.summary, 'missing name/summary: ' + demo.id);
    assert.ok(demo.source, 'missing source: ' + demo.id);
    assert.ok(demo.run, 'missing run command: ' + demo.id);
    assert.ok(demo.mode === 'browser' || demo.mode === 'local', 'bad mode: ' + demo.id);
  }
});

test('every demo source and screenshot resolves to a real file', () => {
  const demos = loadDemos();
  for (const demo of demos) {
    assert.ok(fs.existsSync(path.join(repoRoot, demo.source)), 'missing source: ' + demo.source);
    assert.match(demo.sourceUrl, /^https:\/\/github\.com\/haseeb-heaven\/c-plus\/blob\/develop\//);
    if (demo.screenshot) {
      const shot = path.join(demosDir, demo.screenshot);
      assert.ok(fs.existsSync(shot), 'missing screenshot: ' + demo.screenshot);
      const bytes = fs.readFileSync(shot);
      assert.ok(bytes.length > 100, 'screenshot too small: ' + demo.screenshot);
      assert.equal(bytes.subarray(0, 4).toString('hex'), '89504e47', 'not a PNG: ' + demo.screenshot);
    }
  }
});

test('games, Olive and graphics demos are honestly marked local with run commands', () => {
  const demos = loadDemos();
  for (const id of ['pacman', 'retro-maze-3d', 'olive-sdl', 'olive-still', 'nuklear-gui', 'microui', 'sokol-cube']) {
    const demo = demos.find((item) => item.id === id);
    assert.ok(demo, 'missing demo: ' + id);
    assert.equal(demo.mode, 'local', id + ' must be marked local');
    assert.ok(demo.reason, id + ' needs an honest reason');
    assert.ok(demo.run, id + ' needs a run command');
    assert.ok(demo.screenshot, id + ' needs a screenshot');
    assert.equal(demo.playground, undefined, id + ' must not ship a dead Play button');
  }
});

// ---------- Browser entries ----------

test('every in-browser demo maps to a playground example with the same source', () => {
  const demos = loadDemos().filter((demo) => demo.mode === 'browser');
  assert.ok(demos.length >= 19, 'expected the browser playground set');
  const examples = loadPlaygroundExamples();
  const byId = new Map(examples.map((example) => [example.id, example]));
  for (const demo of demos) {
    assert.ok(demo.playground, 'browser demo without playground id: ' + demo.id);
    const example = byId.get(demo.playground);
    assert.ok(example, 'missing playground example: ' + demo.playground);
    const source = fs.readFileSync(path.join(repoRoot, demo.source), 'utf8');
    assert.equal(example.code.trim(), source.trim(), demo.id + ' playground code drifted from ' + demo.source);
  }
});

test('play URL and click handler navigate to the right playground example', () => {
  const win = loadGalleryApp();
  const gallery = win.CPLUSDemoGallery;
  assert.ok(gallery);
  const demos = win.CPLUS_DEMOS;
  const browserDemo = demos.find((demo) => demo.mode === 'browser');
  assert.ok(browserDemo);
  const expected = '../playground/?example=' + encodeURIComponent(browserDemo.playground);
  assert.equal(gallery.playUrl(browserDemo), expected);
  assert.equal(gallery.playUrl(demos.find((demo) => demo.mode === 'local')), '');
  assert.equal(gallery.openInPlayground(browserDemo), expected);
  assert.equal(win.location.href, expected);
});

test('clicking the Play button in a rendered card opens the playground', () => {
  function makeNode(tag) {
    return {
      tag,
      className: '',
      textContent: '',
      children: [],
      attrs: {},
      listeners: {},
      setAttribute(name, value) { this.attrs[name] = value; },
      appendChild(child) { this.children.push(child); return child; },
      addEventListener(name, fn) { this.listeners[name] = fn; }
    };
  }
  const sandbox = {
    window: { location: { href: '' } },
    console,
    document: {
      createElement: makeNode,
      getElementById: () => null,
      addEventListener: () => {}
    }
  };
  sandbox.window.window = sandbox.window;
  loadScript('demos/demos.js', sandbox);
  loadScript('demos/app.js', sandbox);
  const browserDemo = sandbox.window.CPLUS_DEMOS.find((demo) => demo.mode === 'browser');
  const root = makeNode('div');
  sandbox.window.CPLUSDemoGallery.render(root, [browserDemo]);
  function find(node, predicate) {
    if (predicate(node)) return node;
    for (const child of node.children || []) {
      const found = find(child, predicate);
      if (found) return found;
    }
    return null;
  }
  const button = find(root, (node) => node.tag === 'button' && node.className === 'demo-play');
  assert.ok(button, 'Play button not rendered');
  assert.equal(typeof button.listeners.click, 'function');
  button.listeners.click();
  assert.equal(sandbox.window.location.href, '../playground/?example=' + encodeURIComponent(browserDemo.playground));
});

for (const { name, fn } of tests) {
  await fn();
  passed++;
  console.log('PASS ' + name);
}

console.log('\ndemos gallery tests: ' + passed + ' passed, 0 failed');

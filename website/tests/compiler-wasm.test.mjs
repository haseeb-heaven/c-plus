/*
 * Real C+ WebAssembly compiler tests (same pipeline the browser playground uses).
 *
 * Run from the repository root:
 *   node website/tests/compiler-wasm.test.mjs
 *
 * This test requires Node.js with WebAssembly exception handling support
 * (Node 22+). It compiles and executes C+ source through the bundled lowering
 * frontend, Clang wasm, wasm-ld, and the WASI runtime.
 */
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import { fileURLToPath } from 'node:url';
import { createCPlusCompiler } from '../playground/cplus-wasm/compiler.js';

const testsDir = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(testsDir, '..');

function loadExamples() {
  const sandbox = { window: {}, console, Promise, Error, String, Boolean, Object, Array };
  sandbox.window.window = sandbox.window;
  vm.createContext(sandbox);
  vm.runInContext(
    fs.readFileSync(path.join(root, 'playground', 'examples.js'), 'utf8'),
    sandbox,
    { filename: 'playground/examples.js' }
  );
  return sandbox.window.CPLUS_EXAMPLES;
}

const examples = loadExamples();
const expectedOutputs = {
  hello: 'TEXT Hello, world SIZE 12\nSAME true FIND 7\n',
  array: 'COUNT 3 MIDDLE 20\nFIRST 10 LAST 30\n',
  vector: 'COUNT 3 MIDDLE 20\nFRONT 10 BACK 30\n',
  stack: 'SIZE 3 TOP 30\nPOPPED 30 REMAIN 2\n',
  queue: 'SIZE 3 FRONT 10\nPOPPED 10 REMAIN 2\n',
  set: 'SIZE 2 HAS10 1 HAS9 0\nAFTER_REMOVE 1 HAS20 false\n',
  map: 'SIZE 2 KEY1 100 HAS2 1\nAFTER_REMOVE 1 GET1_RC -1\n',
  'checked-access': 'Caught: STL container index out of bounds\n',
  'raii-drop': 'counter=15\nCounter drop value=15\n',
  'generic-swap': 'i=2,1 d=2.5,1.5\n'
};

const compiler = await createCPlusCompiler();
const tests = [];
let passed = 0;

function test(name, fn) {
  tests.push({ name, fn });
}

for (const example of examples) {
  test('wasm compiler runs playground example: ' + example.id, async () => {
    const result = await compiler.run(example.code);
    assert.equal(result.success, true, 'expected success, stderr: ' + result.stderr);
    assert.equal(result.exitCode, 0);
    if (Object.prototype.hasOwnProperty.call(expectedOutputs, example.id)) {
      assert.equal(result.stdout, expectedOutputs[example.id]);
    } else {
      assert.equal(typeof result.stdout, 'string');
    }
  });
}

test('wasm compiler reports a C+ lowering error as a diagnostic', async () => {
  const result = await compiler.run('int main(void) { int values[2]; return values[5]; }');
  assert.equal(result.success, false);
  assert.notEqual(result.exitCode, 0);
  assert.match(result.stderr, /main\.cp:1:/);
  assert.match(result.stderr, /error:/);
});

test('wasm compiler reports a C syntax error from Clang', async () => {
  const result = await compiler.run('int main(void) { int x = ; return x; }');
  assert.equal(result.success, false);
  assert.notEqual(result.exitCode, 0);
  assert.match(result.stderr, /main\.cp:1:/);
  assert.match(result.stderr, /error:/);
});

test('wasm compiler returns the program exit code', async () => {
  const result = await compiler.run('int main(void) { return 7; }');
  assert.equal(result.success, false);
  assert.equal(result.exitCode, 7);
  assert.equal(result.stdout, '');
});

test('wasm compiler can run the same compiler instance repeatedly', async () => {
  const source = '#include <stdio.h>\nint main(void) { printf("first\\n"); return 0; }\n';
  const first = await compiler.run(source);
  assert.equal(first.success, true, first.stderr);
  assert.equal(first.stdout, 'first\n');
  const second = await compiler.run('#include <stdio.h>\nint main(void) { printf("second\\n"); return 0; }\n');
  assert.equal(second.success, true, second.stderr);
  assert.equal(second.stdout, 'second\n');
});

test('wasm compiler supports source-level function templates (issue #286)', async () => {
  const src = [
    '#include <stdio.h>',
    'template <typename T>',
    'bool swap_values(T *a, T *b) { T t = *a; *a = *b; *b = t; return true; }',
    'int main(void) {',
    '  int i1 = 1, i2 = 2;',
    '  double d1 = 1.5, d2 = 2.5;',
    '  swap_values(&i1, &i2);',
    '  swap_values(&d1, &d2);',
    '  printf("i=%d,%d d=%.1f,%.1f\\n", i1, i2, d1, d2);',
    '  return 0;',
    '}',
  ].join('\n');
  const result = await compiler.run(src);
  assert.equal(result.success, true, result.stderr);
  assert.equal(result.exitCode, 0);
  assert.equal(result.stdout, 'i=2,1 d=2.5,1.5\n');
});

test('wasm compiler instantiates function templates over policy containers (issue #307)', async () => {
  const src = [
    '#include "stdlib/ctl/vector.hp"',
    '#include "stdlib/io.hp"',
    '',
    'template <typename T>',
    'bool swap_vector(vector<T, data_stack> &vec, size_t a, size_t b) {',
    '    size_t len = vec.length();',
    '    if (a >= len || b >= len) return false;',
    '    T temp = vec.at(a);',
    '    vec[a] = vec.at(b);',
    '    vec[b] = temp;',
    '    return true;',
    '}',
    '',
    'int main(void) {',
    '    vector<int, data_stack> v;',
    '    v.push(10); v.push(20); v.push(30);',
    '    swap_vector(v, 0, 2);',
    '    println("Integers: {}", v);',
    '    return 0;',
    '}',
    ''
  ].join('\n');
  const result = await compiler.run(src);
  assert.equal(result.success, true, result.stderr);
  assert.equal(result.exitCode, 0);
  assert.equal(result.stdout, 'Integers: [30, 20, 10]\n');
});

test('wasm compiler reads tokens and lines into managed CTL strings (issue #287)', async () => {
  const src = [
    '#include "stdlib/ctl/string.hp"',
    '',
    'int main(void) {',
    '    string<data_stack> word;',
    '    string<data_stack> line;',
    '    scan(word);',
    '    getline(line);',
    '    println("word=[", word.c_str(), "] len=", word.size());',
    '    println("line=[", line.c_str(), "] len=", line.size());',
    '    return 0;',
    '}',
    ''
  ].join('\n');
  const result = await compiler.run(src, { stdin: 'alpha beta\nthe rest of it\n' });
  assert.equal(result.success, true, result.stderr);
  assert.equal(result.exitCode, 0);
  assert.equal(result.stdout, 'word=[ alpha ] len= 5\nline=[  beta ] len= 5\n');
});

test('wasm compiler appends a managed string to another (issue #291 bug report)', async () => {
  const src = [
    '#include "stdlib/ctl/string.hp"',
    '',
    'int main(void) {',
    '    string<arena> greeting = "Hello";',
    '    string name;',
    '    getline(name);',
    '    greeting.append(name);',
    '    print(greeting);',
    '}',
    ''
  ].join('\n');
  const result = await compiler.run(src, { stdin: 'World\n' });
  assert.equal(result.success, true, result.stderr);
  assert.equal(result.exitCode, 0);
  assert.equal(result.stdout, 'HelloWorld');
});

test('wasm compiler supports generic swap via C _Generic', async () => {
  const src = [
    '#include <stdio.h>',
    'static void swap_int(int *a, int *b) { int t = *a; *a = *b; *b = t; }',
    'static void swap_double(double *a, double *b) { double t = *a; *a = *b; *b = t; }',
    '#define SWAP(a, b) _Generic((a), int: swap_int, double: swap_double)(&(a), &(b))',
    'int main(void) {',
    '  int i1 = 1, i2 = 2;',
    '  double d1 = 1.5, d2 = 2.5;',
    '  SWAP(i1, i2);',
    '  SWAP(d1, d2);',
    '  printf("i=%d,%d d=%.1f,%.1f\\n", i1, i2, d1, d2);',
    '  return 0;',
    '}',
    ''
  ].join('\n');
  const result = await compiler.run(src);
  assert.equal(result.success, true, result.stderr);
  assert.equal(result.stdout, 'i=2,1 d=2.5,1.5\n');
});

for (const entry of tests) {
  try {
    await entry.fn();
    passed++;
    console.log('PASS ' + entry.name);
  } catch (error) {
    console.error('FAIL ' + entry.name);
    throw error;
  }
}

console.log('\nwebsite wasm compiler tests: ' + passed + ' passed, 0 skipped, 0 failed');

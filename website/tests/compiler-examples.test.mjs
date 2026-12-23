/*
 * Native C+ compiler tests for the playground examples.
 *
 * Run from the repository root:
 *   node website/tests/compiler-examples.test.mjs
 *
 * Uses the native compiler (./build/c+ or CPLUS_BIN). Without a compiler the
 * suite skips locally, but exits non-zero when CI is set: a run that skips
 * every case verifies nothing and must not report green. These tests verify
 * that the playground examples are real C+ code, that they print the output
 * they document, and that the compiler reports real diagnostics.
 */
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import vm from 'node:vm';
import { fileURLToPath } from 'node:url';

const testsDir = path.dirname(fileURLToPath(import.meta.url));
const websiteDir = path.resolve(testsDir, '..');
const repoRoot = path.resolve(websiteDir, '..');
const cplus = process.env.CPLUS_BIN || path.join(repoRoot, 'build', 'c+');

const tests = [];
let passed = 0;
let skipped = 0;

function test(name, fn) {
  tests.push({ name, fn });
}

function run(command, args, options = {}) {
  const result = spawnSync(command, args, {
    cwd: repoRoot,
    encoding: 'utf8',
    timeout: options.timeout || 30000,
    ...options
  });
  if (result.error) {
    throw result.error;
  }
  return {
    status: result.status,
    signal: result.signal,
    stdout: result.stdout || '',
    stderr: result.stderr || '',
    output: (result.stdout || '') + (result.stderr || '')
  };
}

function compilerWorks() {
  if (!fs.existsSync(cplus)) {
    return { ok: false, reason: 'compiler not found at ' + cplus };
  }
  try {
    fs.accessSync(cplus, fs.constants.X_OK);
  } catch {
    return { ok: false, reason: 'compiler is not executable at ' + cplus };
  }
  const check = run(cplus, ['--version']);
  if (check.status !== 0 || !/C\+/.test(check.output)) {
    return { ok: false, reason: 'compiler --version failed: ' + check.output.trim() };
  }
  return { ok: true };
}

const compilerState = compilerWorks();
let tempDir = null;

function getTempDir() {
  if (!tempDir) {
    tempDir = fs.mkdtempSync(path.join(os.tmpdir(), 'cplus-compiler-test-'));
  }
  return tempDir;
}

function writeProgram(name, code) {
  const file = path.join(getTempDir(), name);
  fs.writeFileSync(file, code, 'utf8');
  return file;
}

function compile(sourceName, code) {
  const source = writeProgram(sourceName, code);
  const binary = path.join(getTempDir(), sourceName.replace(/\.[^.]+$/, ''));
  const result = run(cplus, [source, '-o', binary]);
  return { result, binary };
}

function loadExamples() {
  const sandbox = {
    window: {},
    console,
    Promise,
    Error,
    String,
    Boolean,
    Object,
    Array
  };
  sandbox.window.window = sandbox.window;
  vm.createContext(sandbox);
  vm.runInContext(
    fs.readFileSync(path.join(websiteDir, 'playground', 'examples.js'), 'utf8'),
    sandbox,
    { filename: 'playground/examples.js' }
  );
  return sandbox.window.CPLUS_EXAMPLES;
}

// Exact stdout for every example the playground ships. Examples with an
// "Expected stdout (exact):" header must also agree with it (checked below),
// so the documented output a reader sees cannot drift from the real output.
const EXPECTED = {
  hello: 'TEXT Hello, world SIZE 12\nSAME true FIND 7\n',
  array: 'COUNT 3 MIDDLE 20\nFIRST 10 LAST 30\n',
  vector: 'COUNT 3 MIDDLE 20\nFRONT 10 BACK 30\n',
  stack: 'SIZE 3 TOP 30\nPOPPED 30 REMAIN 2\n',
  queue: 'SIZE 3 FRONT 10\nPOPPED 10 REMAIN 2\n',
  set: 'SIZE 2 HAS10 1 HAS9 0\nAFTER_REMOVE 1 HAS20 false\n',
  map: 'SIZE 2 KEY1 100 HAS2 1\nAFTER_REMOVE 1 GET1_RC -1\n',
  deque: 'SIZE 3 FRONT 10 BACK 30\nPOPPED 10 REMAIN 2\n',
  list: 'SIZE 3 MIDDLE 20\nPOPPED 30 REMAIN 2\n',
  'forward-list': 'SIZE 3 FRONT 10\nPOPPED 10 REMAIN 2\n',
  'priority-queue': 'SIZE 3 TOP 30\nPOPPED 30 REMAIN 2\n',
  'unordered-map': 'SIZE 2 ALPHA 1 HASBETA 1\nAFTER_REMOVE 1 HASALPHA 0\n',
  'unordered-set': 'SIZE 2 HAS7 1 HAS4 0\nAFTER_REMOVE 1 HAS3 false\n',
  'flat-map-set': 'MAP 2 KEY1 100\nSET 2 HAS10 1\n',
  'checked-access': 'Caught: STL container index out of bounds\n',
  'raii-drop': 'counter=15\nCounter drop value=15\n',
  'generic-swap': 'i=2,1 d=2.5,1.5\n'
};

const DOC_MARKER = 'Expected stdout (exact):';

// The header comment an example shows to the reader, as plain stdout text.
function documentedOutput(code) {
  const start = code.indexOf(DOC_MARKER);
  if (start < 0) {
    return null;
  }
  const lines = [];
  for (const line of code.slice(start + DOC_MARKER.length).split('\n').slice(1)) {
    if (!line.startsWith(' * ')) {
      break;
    }
    lines.push(line.replace(/^ \* +/, ''));
  }
  return lines.length ? lines.join('\n') + '\n' : null;
}

test('native compiler reports its version', () => {
  const result = run(cplus, ['--version']);
  assert.equal(result.status, 0);
  assert.match(result.stdout, /^C\+ \d+\.\d+\.\d+/);
});

test('playground examples compile and run with the native compiler', () => {
  const examples = loadExamples();
  assert.ok(examples.length >= 4);

  for (const example of examples) {
    const expected = EXPECTED[example.id];
    assert.ok(expected, 'missing expected output for example: ' + example.id);

    const documented = documentedOutput(example.code);
    if (documented !== null) {
      assert.equal(documented, expected, example.id + ' does not match the output it documents');
    }

    const { result, binary } = compile(example.id + '.cp', example.code);
    assert.equal(result.status, 0, example.id + ' failed to compile:\n' + result.output);

    const runResult = run(binary, []);
    assert.equal(runResult.status, 0, example.id + ' failed at runtime:\n' + runResult.output);
    assert.equal(runResult.stdout, expected, example.id + ' printed unexpected output');
  }
});

test('standard C-compatible program compiles and runs', () => {
  const source = [
    '#include <stdio.h>',
    '',
    'int main(void) {',
    '    printf("standard C ok\\n");',
    '    return 0;',
    '}'
  ].join('\n');

  const { result, binary } = compile('standard.c', source);
  assert.equal(result.status, 0, result.output);

  const runResult = run(binary, []);
  assert.equal(runResult.status, 0, runResult.output);
  assert.equal(runResult.stdout, 'standard C ok\n');
});

test('C+ class with RAII drop() runs cleanup at scope exit', () => {
  const example = loadExamples().find((item) => item.id === 'raii-drop');
  assert.ok(example);

  const { result, binary } = compile('raii-drop.cp', example.code);
  assert.equal(result.status, 0, result.output);

  const runResult = run(binary, []);
  assert.equal(runResult.status, 0, runResult.output);
  assert.match(runResult.stdout, /counter=15/);
  assert.match(runResult.stdout, /Counter drop value=15/);
});

test('compile-time bounds violation is rejected', () => {
  const source = [
    'int main(void) {',
    '    int values[4] = {0};',
    '    values[20] = 1;',
    '    return 0;',
    '}'
  ].join('\n');

  const { result } = compile('bounds-fail.cp', source);
  assert.notEqual(result.status, 0, 'bounds violation must fail compilation');
  assert.match(result.output, /\[CPLUS-BOUNDS\]/);
});

test('invalid syntax and type errors are rejected', () => {
  const syntax = 'int main(void) {\n    int x = ;\n    return 0;\n}\n';
  const syntaxResult = compile('syntax-fail.cp', syntax);
  assert.notEqual(syntaxResult.result.status, 0, 'syntax error must fail compilation');
  assert.match(syntaxResult.result.output, /error:/);

  const typeError = [
    'struct Item { int value; };',
    '',
    'int main(void) {',
    '    struct Item *item = 0;',
    '    int wrong = item;',
    '    return wrong;',
    '}'
  ].join('\n');
  const typeResult = compile('type-fail.cp', typeError);
  assert.notEqual(typeResult.result.status, 0, 'type error must fail compilation');
  assert.match(typeResult.result.output, /error:/);
});

test('multiple sequential program runs give the same output', () => {
  const example = loadExamples().find((item) => item.id === 'hello');
  const { result, binary } = compile('sequential-hello.cp', example.code);
  assert.equal(result.status, 0, result.output);

  const first = run(binary, []);
  const second = run(binary, []);
  assert.equal(first.status, 0, first.output);
  assert.equal(second.status, 0, second.output);
  assert.equal(first.stdout, EXPECTED.hello);
  assert.equal(second.stdout, EXPECTED.hello);
});

test('each program run returns its own exit status', () => {
  const source = [
    '#include <stdio.h>',
    '',
    'int main(void) {',
    '    printf("exit check\\n");',
    '    return 7;',
    '}'
  ].join('\n');
  const { result, binary } = compile('exit-status.c', source);
  assert.equal(result.status, 0, result.output);

  const runResult = run(binary, []);
  assert.equal(runResult.status, 7);
  assert.equal(runResult.stdout, 'exit check\n');
});

function cleanup() {
  if (tempDir) {
    fs.rmSync(tempDir, { recursive: true, force: true });
  }
}

if (!compilerState.ok) {
  console.log('SKIP native compiler tests: ' + compilerState.reason);
  skipped = tests.length;
  cleanup();
  console.log('\ncompiler example tests: 0 passed, ' + skipped + ' skipped, 0 failed');
  if (process.env.CI) {
    // A run that skips every case verifies nothing; in CI that is a failure,
    // not a pass. The website-tests workflow builds build/c+ for this suite.
    console.error('FAIL native compiler missing in CI: all ' + skipped + ' cases skipped');
    process.exit(1);
  }
  process.exit(0);
}

try {
  for (const { name, fn } of tests) {
    try {
      await fn();
      passed++;
      console.log('PASS ' + name);
    } catch (error) {
      console.error('FAIL ' + name);
      throw error;
    }
  }
} finally {
  cleanup();
}

console.log('\ncompiler example tests: ' + passed + ' passed, ' + skipped + ' skipped, 0 failed');

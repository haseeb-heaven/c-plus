/*
 * Native C+ compiler tests for the playground examples.
 *
 * Run from the repository root:
 *   node website/tests/compiler-examples.test.mjs
 *
 * Uses the native compiler (./build/c+ or CPLUS_BIN). Skips cleanly when the
 * compiler binary is not built. These tests verify that the playground
 * examples are real C+ code and that the compiler reports real diagnostics.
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

const EXPECTED = {
  hello: 'Greeting: Hello, C+! (length 10)\n',
  'checked-access': 'Caught: STL container index out of bounds\n',
  'raii-drop': 'counter=15\nCounter drop value=15\n',
  'zero-heap': 'Array: [10, 20, 30]\nVector: [1, 2] (len=2)\nGreeting: Hello, C+!\n'
};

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

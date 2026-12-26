import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createCPlusCompiler } from '../../../website/playground/cplus-wasm/compiler.js';

const here = path.dirname(fileURLToPath(import.meta.url));
const compiler = await createCPlusCompiler();
const uaf = fs.readFileSync(path.join(here, 'wasm_uaf_neg.cp'), 'utf8');
const rUaf = await compiler.run(uaf);
const uafCaught = !rUaf.success && /CPLUS-LIFETIME/.test(rUaf.stderr || '') && /use-after-free/.test(rUaf.stderr || '');
console.log('uaf_parity=' + (uafCaught ? 'OK' : 'GAP accepted exit=' + rUaf.exitCode + ' stdout=' + JSON.stringify(rUaf.stdout).trim()));
const rBounds = await compiler.run('int main(void) { int a[2] = {1, 2}; return a[5]; }');
console.log('bounds_parity=' + (!rBounds.success && /CPLUS-BOUNDS/.test(rBounds.stderr || '') ? 'OK' : 'GAP'));
const dyn = '#include <stdio.h>\nint main(void) { int a[3] = {1, 2, 3}; volatile int i = 5; printf("%d\\n", a[i]); return 0; }';
const rDyn = await compiler.run(dyn);
console.log('dynamic_bounds_parity=' + (!rDyn.success && /outside the bounds/.test(rDyn.stderr || '') ? 'OK' : 'GAP'));
compiler.dispose();

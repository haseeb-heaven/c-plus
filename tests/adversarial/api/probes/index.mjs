import { baselineProbes } from "./baseline.mjs";
import { parserProbes } from "./parser.mjs";
import { schemaProbes, sourceSizeProbes } from "./schema.mjs";
import { compilerProbes } from "./compiler.mjs";
import { runtimeProbes } from "./runtime.mjs";
import { limitsProbes } from "./limits.mjs";
import { artifactProbes } from "./artifacts.mjs";

export function allProbes() {
  return [...baselineProbes(), ...parserProbes(), ...schemaProbes(), ...sourceSizeProbes(), ...compilerProbes(), ...runtimeProbes(), ...limitsProbes(), ...artifactProbes()];
}

export function findProbe(id) {
  return allProbes().find((probe) => probe.id === id) ?? null;
}

export const CATEGORIES = [
  "contract",
  "request-parser",
  "schema-validation",
  "filename-traversal",
  "source-size",
  "compiler-crash",
  "wasm-malformed-artifact",
  "wasi-timeout",
  "memory-exhaustion",
  "filesystem-isolation",
  "network-isolation",
  "concurrency",
  "rate-limit",
  "quota",
  "response-consistency",
  "artifacts",
];

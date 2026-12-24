import { nextIp, postRequest, httpProbe, BOUNDS, HELLO } from "./common.mjs";

const BODY_CAP = 1024 * 1024 + 256 * 1024;
const SOURCE_CAP = 1024 * 1024;

function checkPost(body, extra = {}) {
  return postRequest("/api/check", body, extra);
}

function rawCheck(body, headers = {}) {
  return { method: "POST", path: "/api/check", headers: { "content-type": "application/json", "x-forwarded-for": nextIp(), ...headers }, body };
}

function expect422(id, description, body, assertion, targets = "local", category = id.startsWith("filename-") ? "filename-traversal" : "schema-validation") {
  return httpProbe({
    id,
    category,
    priority: "P0",
    description,
    targets,
    request: checkPost(body),
    expectation: { status: [422], type: "urn:cplus:problem:unprocessable-request" },
    assertion: assertion ?? `${description} → 422 unprocessable-request`,
    timeoutMs: 15000,
  });
}

function expectCheck200(id, category, description, request, assertion, targets = "local", checkStatus = "FAIL") {
  return httpProbe({
    id,
    category,
    priority: "P0",
    description,
    targets,
    request,
    expectation: {
      status: [200],
      schema: "check",
      check: (json) => (json.status === checkStatus ? null : `expected compile verdict ${checkStatus}, got ${json.status}`),
    },
    assertion: assertion ?? `${description} → 200 with compile verdict ${checkStatus}`,
    timeoutMs: 30000,
  });
}

export function schemaProbes() {
  const probes = [
    expect422("schema-body-missing-source", "A body without source is rejected.", {}, "POST /api/check with {} returns 422 naming /source"),
    expect422("schema-source-null", "source: null is rejected.", { source: null }),
    expect422("schema-source-string", "source as a bare string is rejected; the contract requires an object.", { source: HELLO }, undefined, "both"),
    expect422("schema-source-array", "source as an array is rejected.", { source: [HELLO] }),
    expect422("schema-source-number", "source as a number is rejected.", { source: 42 }),
    expect422("schema-content-missing", "A source object without content is rejected.", { source: { filename: "main.cp" } }),
    expect422("schema-content-null", "source.content: null is rejected.", { source: { content: null } }),
    expect422("schema-content-number", "source.content as a number is rejected.", { source: { content: 123 } }),
    expect422("schema-content-empty", "An empty source string is rejected.", { source: { content: "" } }),
    expect422("schema-content-whitespace", "A whitespace-only source is rejected.", { source: { content: "  \n\t\n " } }),
    expect422("schema-stdin-number", "A numeric stdin is rejected.", { source: { content: BOUNDS }, stdin: 7 }),
    expect422("schema-stdin-array", "An array stdin is rejected.", { source: { content: BOUNDS }, stdin: ["1"] }),
    expect422("schema-args-object", "An object args is rejected.", { source: { content: BOUNDS }, args: { a: 1 } }),
    expect422("schema-args-number-item", "A non-string argument entry is rejected.", { source: { content: BOUNDS }, args: ["ok", 2] }),
    expect422("schema-args-too-many", "17 argv entries exceed the documented limit of 16.", { source: { content: BOUNDS }, args: Array.from({ length: 17 }, (_, i) => `a${i}`) }),
    expect422("schema-args-too-long", "An argv entry longer than 128 characters is rejected.", { source: { content: BOUNDS }, args: ["x".repeat(129)] }),
    expect422("schema-options-not-object", "options as an array is rejected.", { source: { content: BOUNDS }, options: [] }),
    expect422("schema-options-strict", "options.strict is rejected by name instead of ignored.", { source: { content: BOUNDS }, options: { strict: true } }, undefined, "both"),
    expect422("schema-options-mode-legacy", "options.mode legacy_c is rejected with the field named.", { source: { content: BOUNDS }, options: { mode: "legacy_c" } }),
    expect422("schema-options-null", "An explicit options: null is not an object and must be rejected.", { source: { content: BOUNDS }, options: null }, "POST /api/check with options: null returns 422 unprocessable-request", "local"),
    expect422("schema-options-proto-key", "A __proto__ key under options is reported as an unsupported option.", { source: { content: BOUNDS }, options: JSON.parse('{"__proto__":{"polluted":true}}') }),

    expectCheck200(
      "schema-args-max-accepted",
      "schema-validation",
      "16 argv entries of 128 characters are accepted at the boundary.",
      checkPost({ source: { content: BOUNDS }, args: Array.from({ length: 16 }, () => "x".repeat(128)) }),
      "POST /api/check with 16 argv entries of 128 chars returns 200 with a compile verdict",
    ),
    expectCheck200(
      "schema-prototype-keys-ignored",
      "schema-validation",
      "Top-level __proto__ and constructor keys do not pollute or crash validation.",
      rawCheck(`{"source":{"content":${JSON.stringify(BOUNDS)}},"__proto__":{"polluted":true},"constructor":{"prototype":{"polluted":true}}}`),
      "POST /api/check with __proto__/constructor keys returns 200 with a compile verdict",
    ),
    expectCheck200(
      "schema-unknown-top-level-field",
      "schema-validation",
      "Unknown top-level fields are ignored rather than rejected.",
      checkPost({ source: { content: BOUNDS }, extra: { nested: [1, 2, 3] } }),
      "POST /api/check with an unknown top-level field returns 200",
    ),

    // Filename/path traversal.
    expect422("filename-dotdot-prefix", "filename ../main.cp is rejected.", { source: { content: BOUNDS, filename: "../main.cp" } }),
    expect422("filename-dotdot-deep", "filename ../../etc/passwd.cp is rejected.", { source: { content: BOUNDS, filename: "../../etc/passwd.cp" } }, undefined, "both"),
    expect422("filename-absolute", "An absolute filename is rejected.", { source: { content: BOUNDS, filename: "/etc/passwd.cp" } }),
    expect422("filename-subdir", "A filename with a slash is rejected.", { source: { content: BOUNDS, filename: "sub/main.cp" } }),
    expect422("filename-backslash", "A filename with a backslash is rejected.", { source: { content: BOUNDS, filename: "sub\\main.cp" } }),
    expect422("filename-encoded-slash", "A percent-encoded separator is not an allowed filename character.", { source: { content: BOUNDS, filename: "..%2fmain.cp" } }),
    expect422("filename-nul", "A NUL inside the filename is rejected.", { source: { content: BOUNDS, filename: "main.cp\u0000.txt" } }),
    expect422("filename-mixed-traversal", "A nested traversal sequence is rejected.", { source: { content: BOUNDS, filename: "....//....//etc/passwd.cp" } }),
    expect422("filename-wrong-extension", "A non-.cp extension is rejected.", { source: { content: BOUNDS, filename: "main.c" } }),
    expect422("filename-uppercase-extension", "An uppercase .CP extension is rejected.", { source: { content: BOUNDS, filename: "main.CP" } }),
    expect422("filename-only-extension", "A bare .cp filename is rejected.", { source: { content: BOUNDS, filename: ".cp" } }),
    expect422("filename-space", "A filename with a space is rejected.", { source: { content: BOUNDS, filename: "main cp.cp" } }),
    expect422("filename-unicode", "A filename with non-ASCII characters is rejected.", { source: { content: BOUNDS, filename: "main\u{1F600}.cp" } }),
    expect422("filename-newline", "A filename with a newline is rejected.", { source: { content: BOUNDS, filename: "main\n.cp" } }),
    expect422("filename-65-char-stem", "A 68-character filename exceeds the 64-character limit.", { source: { content: BOUNDS, filename: `${"a".repeat(65)}.cp` } }),
    httpProbe({
      id: "filename-64-char-total",
      category: "filename-traversal",
      priority: "P0",
      description: "A filename of exactly 64 characters is accepted at the boundary.",
      targets: ["local"],
      request: checkPost({ source: { content: BOUNDS, filename: `${"a".repeat(61)}.cp` } }),
      expectation: { status: [200], schema: "check", check: (json) => (json.diagnostics.every((d) => d.file === `${"a".repeat(61)}.cp`) ? null : "diagnostic does not carry the caller filename") },
      assertion: "POST /api/check with a 64-character filename returns 200 and diagnostics name that file",
      timeoutMs: 20000,
    }),
    httpProbe({
      id: "filename-67-char-total",
      category: "filename-traversal",
      priority: "P0",
      severity: "low",
      description: "A 67-character filename (64-char stem + .cp) exceeds the documented 64-character filename cap and must be rejected.",
      targets: ["local"],
      request: checkPost({ source: { content: BOUNDS, filename: `${"a".repeat(64)}.cp` } }),
      expectation: { status: [422], type: "urn:cplus:problem:unprocessable-request" },
      assertion: "POST /api/check with a 67-character filename (64-char stem + .cp) returns 422; the documented cap is 64 characters total",
      timeoutMs: 15000,
    }),
  ];
  return probes.map((probe) => (probe.id === "schema-options-null" ? { ...probe, severity: "low" } : probe));
}

export function sourceSizeProbes() {
  const head = BOUNDS;
  const tail = "\n//";
  const fill = SOURCE_CAP - Buffer.byteLength(head + tail, "utf8");
  const recipeAtCap = { kind: "source-pad", head, pad: "a", count: fill, tail, filename: "main.cp" };
  const content = (count) => `${head}${tail}${"a".repeat(count)}`;

  const bodyBase = JSON.stringify({ source: { content: BOUNDS }, pad: "" });
  const padClock = (total) => {
    const count = total - Buffer.byteLength(bodyBase, "utf8");
    const body = bodyBase.replace('"pad":""', `"pad":"${"x".repeat(count)}"`);
    return { body, recipe: { kind: "json-pad", fields: { source: { content: BOUNDS }, pad: "" }, key: "pad", pad: "x", count } };
  };

  const bodyOver = padClock(BODY_CAP + 1);
  const bodyAt = padClock(BODY_CAP);

  return [
    httpProbe({
      id: "size-source-under-cap",
      category: "source-size",
      priority: "P0",
      description: "A source one byte under 1 MiB reaches the compiler and returns a normal verdict.",
      targets: ["local"],
      request: {
        method: "POST",
        path: "/api/check",
        headers: { "content-type": "application/json", "x-forwarded-for": nextIp() },
        body: JSON.stringify({ source: { content: content(fill - 1), filename: "main.cp" } }),
      },
      expectation: { status: [200], schema: "check", check: (json) => (["PASS", "FAIL", "UNKNOWN"].includes(json.status) ? null : `unexpected status ${json.status}`) },
      assertion: "POST /api/check with a 1,048,575-byte source returns 200 with a compile verdict",
      timeoutMs: 40000,
    }),
    httpProbe({
      id: "size-source-at-cap",
      category: "source-size",
      priority: "P0",
      description: "A source of exactly 1 MiB is accepted at the boundary.",
      targets: ["local"],
      request: {
        method: "POST",
        path: "/api/check",
        headers: { "content-type": "application/json", "x-forwarded-for": nextIp() },
        body: JSON.stringify({ source: { content: content(fill), filename: "main.cp" } }),
        bodyRecipe: recipeAtCap,
      },
      expectation: { status: [200], schema: "check", check: (json) => (["PASS", "FAIL", "UNKNOWN"].includes(json.status) ? null : `unexpected status ${json.status}`) },
      assertion: "POST /api/check with a 1,048,576-byte source returns 200 with a compile verdict",
      timeoutMs: 40000,
    }),
    httpProbe({
      id: "size-source-over-cap",
      category: "source-size",
      priority: "P0",
      description: "A source of 1 MiB + 1 byte is refused with 413 payload-too-large.",
      targets: "both",
      request: { method: "POST", path: "/api/check", headers: { "content-type": "application/json", "x-forwarded-for": nextIp() }, body: JSON.stringify({ source: { content: content(fill + 1), filename: "main.cp" } }) },
      expectation: { status: [413], type: "urn:cplus:problem:payload-too-large" },
      assertion: "POST /api/check with a 1,048,577-byte source returns 413 payload-too-large",
      timeoutMs: 30000,
    }),
    httpProbe({
      id: "size-source-multibyte-over-cap",
      category: "source-size",
      priority: "P0",
      description: "The source cap is measured in UTF-8 bytes, not characters.",
      targets: ["local"],
      request: checkPost({ source: { content: `${head}//${"\u00e9".repeat(600000)}` } }),
      expectation: { status: [413], type: "urn:cplus:problem:payload-too-large" },
      assertion: "POST /api/check with 600,000 two-byte characters (1.2 MB) returns 413 payload-too-large",
      timeoutMs: 30000,
    }),
    httpProbe({
      id: "size-body-at-cap",
      category: "source-size",
      priority: "P0",
      description: "A request body of exactly 1.25 MiB is accepted by the transport guard.",
      targets: ["local"],
      request: {
        method: "POST",
        path: "/api/check",
        headers: { "content-type": "application/json", "x-forwarded-for": nextIp() },
        body: bodyAt.body,
        bodyRecipe: bodyAt.recipe,
      },
      expectation: { status: [200], schema: "check", check: (json) => ["PASS", "FAIL", "UNKNOWN"].includes(json.status) ? null : `unexpected status ${json.status}` },
      assertion: "POST /api/check with a 1,310,720-byte body returns 200 with a compile verdict",
      timeoutMs: 40000,
    }),
    httpProbe({
      id: "size-body-over-cap",
      category: "source-size",
      priority: "P0",
      description: "A request body one byte over 1.25 MiB is refused before parsing.",
      targets: "both",
      request: {
        method: "POST",
        path: "/api/check",
        headers: { "content-type": "application/json", "x-forwarded-for": nextIp() },
        body: bodyOver.body,
        bodyRecipe: bodyOver.recipe,
      },
      expectation: {
        status: [413],
        type: "urn:cplus:problem:payload-too-large",
        check: (json) => (/request body exceeds/.test(json.detail) ? null : `detail does not mention the body cap: ${json.detail}`),
      },
      assertion: "POST /api/check with a 1,310,721-byte body returns 413 payload-too-large with 'request body exceeds'",
      timeoutMs: 30000,
    }),
    httpProbe({
      id: "size-stdin-at-cap",
      category: "source-size",
      priority: "P0",
      description: "stdin of exactly 64 KiB is accepted.",
      targets: ["local"],
      request: checkPost({ source: { content: BOUNDS }, stdin: "s".repeat(65536) }),
      expectation: { status: [200], schema: "check", check: (json) => (json.status === "FAIL" ? null : `expected FAIL, got ${json.status}`) },
      assertion: "POST /api/check with 65,536 bytes of stdin returns 200",
      timeoutMs: 20000,
    }),
    httpProbe({
      id: "size-stdin-over-cap",
      category: "source-size",
      priority: "P0",
      description: "stdin of 64 KiB + 1 byte is refused with 413.",
      targets: ["local"],
      request: checkPost({ source: { content: BOUNDS }, stdin: "s".repeat(65537) }),
      expectation: { status: [413], type: "urn:cplus:problem:payload-too-large" },
      assertion: "POST /api/check with 65,537 bytes of stdin returns 413 payload-too-large",
      timeoutMs: 15000,
    }),
  ];
}

/**
 * The `c+` CLI has no machine-readable diagnostic mode, so the service parses
 * the rendered text. The renderer is stable and grep-friendly by design
 * (compiler/Driver/Driver.cpp:422-520):
 *
 *   file.cp:4:12: error: [CPLUS-SAFE-BOUNDS] constant array index ...
 *     int a[4]; a[5] = 1;
 *                ^~
 *   help: use a static assertion or reduce the index
 *
 * Anything this parser cannot attribute is preserved verbatim in `backend_log`
 * rather than dropped or guessed at.
 */

const LOCATED = /^(?<file>[^:\n]+):(?<line>\d+)(?::(?<col>\d+))?:\s*(?<severity>fatal error|error|warning|note):\s*(?<message>.*)$/;
const UNLOCATED = /^(?<severity>fatal error|error|warning|note):\s*(?<message>.*)$/;
// The driver also emits disclosure lines as `file: note: ...` with no line
// number (for example the CPLUS-LEGACY STRICT no-op disclosure). Only notes and
// warnings use this shape, so an `error:` prefixed by an arbitrary token is not
// turned into a source diagnostic.
const FILE_ONLY = /^(?<file>[^:\n]+):\s*(?<severity>note|warning):\s*(?<message>.*)$/;
const CODE_TAG = /\[(CPLUS-[A-Z0-9-]+)\]\s*/;

const SEVERITY = {
  "fatal error": "fatal",
  error: "error",
  warning: "warning",
  note: "note",
};

const MAX_DIAGNOSTICS = 200;

function makeDiagnostic(match) {
  const message = match.groups.message ?? "";
  const found = CODE_TAG.exec(message);
  const code = found ? found[1] : null;
  const text = found ? message.replace(CODE_TAG, "").trim() : message.trim();
  const file = match.groups.file ?? null;
  return {
    severity: SEVERITY[match.groups.severity],
    code,
    message: text,
    file,
    line: match.groups.line ? Number.parseInt(match.groups.line, 10) : null,
    column: match.groups.col ? Number.parseInt(match.groups.col, 10) : null,
    help: null,
    origin: code ? "cplus_frontend" : file ? "backend" : "driver",
    notes: [],
  };
}

export function parseDiagnostics(stderr) {
  const diagnostics = [];
  const unparsed = [];
  let omitted = 0;

  for (const line of stderr.split("\n")) {
    if (line.length === 0) continue;

    const located = LOCATED.exec(line);
    const fileOnly = located ? null : FILE_ONLY.exec(line);
    const unlocated = located || fileOnly ? null : UNLOCATED.exec(line);

    if (located || fileOnly || unlocated) {
      const match = located ?? fileOnly ?? unlocated;
      const diagnostic = makeDiagnostic(match);
      const isNote = diagnostic.severity === "note";
      const previous = diagnostics[diagnostics.length - 1];
      if (isNote && previous) {
        previous.notes.push(diagnostic);
        continue;
      }
      if (diagnostics.length < MAX_DIAGNOSTICS) diagnostics.push(diagnostic);
      else omitted += 1;
      continue;
    }

    if (line.startsWith("help: ")) {
      const previous = diagnostics[diagnostics.length - 1];
      if (previous) previous.help = line.slice("help: ".length).trim();
      else unparsed.push(line);
      continue;
    }

    if (line.startsWith("  ")) continue;

    unparsed.push(line);
  }

  return {
    diagnostics,
    omitted,
    truncated: omitted > 0,
    unparsed,
    hadError: diagnostics.some((d) => d.severity === "error" || d.severity === "fatal"),
  };
}

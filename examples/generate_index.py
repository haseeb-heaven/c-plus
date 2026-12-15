#!/usr/bin/env python3
"""Generate examples/index.html: one offline page for every C+ example.

The page embeds each example's source, so it works from file:// with no
network access.  Features: search, category filter, syntax highlighting,
copy, in-place edit and a Run panel that shows the exact shell command plus
the recorded proof output (examples/apps/out/proof.txt).
"""
from __future__ import annotations

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent
EXAMPLES = ROOT
OUT = EXAMPLES / "index.html"
PROOF = EXAMPLES / "apps" / "out" / "proof.txt"

CATEGORY_NAMES = {
    "apps/calculator": "Calculator",
    "apps/games": "Games",
    "apps/media": "Media",
    "cplus_stl": "STL containers",
    "stdlibs": "Standard library",
    "nuklear_gui": "Nuklear GUI",
    "microui": "microui GUI",
    "safelibs": "SafeLibs",
    "modern_c_ports": "Modern C ports",
    "stb_demos": "stb demos",
    "sokol_demos": "sokol demos",
}

APP_BUILD = {
    "calculator_cli": "sh examples/apps/build.sh calculator_cli",
    "calculator_tui": "sh examples/apps/build.sh calculator_tui",
    "calculator_gui": "sh examples/apps/build.sh calculator_gui",
    "tic_tac_toe_cli": "sh examples/apps/build.sh tic_tac_toe_cli",
    "snake_gui": "sh examples/apps/build.sh snake_gui",
    "maze3d_gui": "sh examples/apps/build.sh maze3d_gui",
    "image_proof": "sh examples/apps/build.sh image_proof",
    "text_proof": "sh examples/apps/build.sh text_proof",
    "audio_proof": "sh examples/apps/build.sh audio_proof",
    "video_proof": "sh examples/apps/build.sh video_proof",
}

APP_RUN = {
    "calculator_cli": "CPLUS_PROOF=1 ./examples/apps/out/calculator_cli",
    "calculator_tui": "CPLUS_PROOF=1 ./examples/apps/out/calculator_tui",
    "calculator_gui": "GUI_PROOF=1 SDL_VIDEODRIVER=dummy ./examples/apps/out/calculator_gui",
    "tic_tac_toe_cli": "CPLUS_PROOF=1 ./examples/apps/out/tic_tac_toe_cli",
    "snake_gui": "GUI_PROOF=1 SDL_VIDEODRIVER=dummy ./examples/apps/out/snake_gui",
    "maze3d_gui": "RAYLIB_PROOF=1 ./examples/apps/out/maze3d_gui",
    "image_proof": "./examples/apps/out/image_proof",
    "text_proof": "./examples/apps/out/text_proof",
    "audio_proof": "./examples/apps/out/audio_proof",
    "video_proof": "./examples/apps/out/video_proof",
}

KEYWORDS = [
    "class", "struct", "enum", "union", "typedef", "template", "typename",
    "namespace", "using", "public", "private", "protected", "virtual",
    "override", "const", "constexpr", "static", "inline", "extern", "return",
    "if", "else", "for", "while", "do", "switch", "case", "default", "break",
    "continue", "goto", "new", "delete", "try", "catch", "throw", "this",
    "true", "false", "nullptr", "NULL", "void", "int", "float", "double",
    "char", "bool", "long", "short", "unsigned", "signed", "size_t", "auto",
    "print", "println", "scan", "error", "string", "vector", "map", "defer",
    "let", "mut", "match", "defer", "async", "await", "import", "from",
]


def description(text: str) -> str:
    match = re.search(r"/\*(.*?)\*/", text, re.DOTALL)
    if not match:
        return ""
    body = match.group(1)
    lines = [re.sub(r"^\s*\*?\s?", "", line).strip() for line in body.splitlines()]
    lines = [line for line in lines if line]
    first = " ".join(lines[:2]).strip()
    if len(first) > 220:
        first = first[:217].rstrip() + "..."
    return first


def load_proofs() -> dict[str, str]:
    proofs: dict[str, str] = {}
    if not PROOF.exists():
        return proofs
    for line in PROOF.read_text(encoding="utf-8", errors="replace").splitlines():
        match = re.match(r"PASS\s+(\S+)\s+(.*)", line)
        if match:
            name, detail = match.group(1), match.group(2).strip()
            # proof.txt joins multi-line stdout with spaces.
            proofs[name] = detail
    return proofs


def collect() -> list[dict]:
    proofs = load_proofs()
    items: list[dict] = []
    for path in sorted(EXAMPLES.rglob("*.cp")):
        rel = path.relative_to(EXAMPLES)
        if "out" in rel.parts:
            continue
        parts = rel.parts
        category = CATEGORY_NAMES.get(
            "/".join(parts[:2]) if len(parts) > 1 else parts[0],
            CATEGORY_NAMES.get(parts[0] if len(parts) > 1 else "", "Examples"),
        )
        if len(parts) == 1:
            category = "Examples"
        name = path.stem
        text = path.read_text(encoding="utf-8", errors="replace")
        build = APP_BUILD.get(
            name,
            f"./build/c+ build examples/{rel} --default -I. -o out/{name}",
        )
        run = APP_RUN.get(name, f"./out/{name}")
        items.append(
            {
                "name": name,
                "path": f"examples/{rel}",
                "category": category,
                "description": description(text),
                "source": text,
                "build": build,
                "run": run,
                "proof": proofs.get(name, ""),
            }
        )
    return items


PAGE = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>C+ examples</title>
<style>
  :root {
    --bg: #0d1117; --panel: #161b22; --panel2: #1f2630; --text: #e6edf3;
    --muted: #8b949e; --accent: #58a6ff; --green: #3fb950; --border: #30363d;
    --code: #0b1020;
  }
  * { box-sizing: border-box; }
  body { margin: 0; font: 15px/1.5 -apple-system, BlinkMacSystemFont, "Segoe UI",
         Roboto, Helvetica, Arial, sans-serif; background: var(--bg); color: var(--text); }
  header { position: sticky; top: 0; z-index: 10; display: flex; gap: 12px;
           align-items: center; padding: 12px 16px; background: var(--panel);
           border-bottom: 1px solid var(--border); flex-wrap: wrap; }
  header h1 { font-size: 17px; margin: 0 12px 0 0; white-space: nowrap; }
  header h1 span { color: var(--accent); }
  input[type=search], select { background: var(--panel2); color: var(--text);
           border: 1px solid var(--border); border-radius: 6px; padding: 7px 10px;
           font: inherit; }
  input[type=search] { flex: 1 1 260px; min-width: 180px; }
  .layout { display: grid; grid-template-columns: 330px minmax(0, 1fr); height:
            calc(100vh - 56px); }
  nav { border-right: 1px solid var(--border); overflow: auto; background:
        var(--panel); }
  nav .group { padding: 8px 12px 4px; color: var(--muted); font-size: 12px;
              text-transform: uppercase; letter-spacing: .06em; }
  nav button.item { display: block; width: 100%; text-align: left; background:
        none; border: 0; color: var(--text); padding: 8px 12px; cursor: pointer;
        font: inherit; border-left: 3px solid transparent; }
  nav button.item:hover { background: var(--panel2); }
  nav button.item.active { background: var(--panel2); border-left-color: var(--accent); }
  nav button.item small { display: block; color: var(--muted); font-size: 12px;
        overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
  main { overflow: auto; padding: 20px 24px 60px; }
  .meta h2 { margin: 0 0 4px; font-size: 22px; }
  .meta .path { color: var(--muted); font-family: ui-monospace, SFMono-Regular,
        Menlo, monospace; font-size: 13px; }
  .meta p { color: #c9d1d9; max-width: 900px; }
  .pill { display: inline-block; padding: 2px 8px; border-radius: 999px;
        background: rgba(88,166,255,.15); color: var(--accent); font-size: 12px;
        margin-bottom: 8px; }
  .toolbar { display: flex; gap: 8px; flex-wrap: wrap; margin: 14px 0; }
  button.action { background: var(--panel2); color: var(--text); border: 1px solid
        var(--border); border-radius: 6px; padding: 7px 12px; cursor: pointer;
        font: inherit; }
  button.action:hover { border-color: var(--accent); color: var(--accent); }
  button.action.primary { background: #238636; border-color: #2ea043; color: #fff; }
  pre { background: var(--code); border: 1px solid var(--border); border-radius:
        8px; padding: 16px; overflow: auto; font: 13px/1.55 ui-monospace,
        SFMono-Regular, Menlo, monospace; }
  textarea.editor { width: 100%; min-height: 420px; background: var(--code);
        color: var(--text); border: 1px solid var(--accent); border-radius: 8px;
        padding: 16px; font: 13px/1.55 ui-monospace, SFMono-Regular, Menlo,
        monospace; resize: vertical; }
  .tok-k { color: #ff7b72; } .tok-s { color: #a5d6ff; } .tok-c { color: #8b949e;
        font-style: italic; } .tok-n { color: #79c0ff; } .tok-p { color: #d2a8ff; }
  .runbox { border: 1px solid var(--border); border-radius: 8px; padding: 14px;
        background: var(--panel); margin-top: 14px; }
  .runbox code { color: var(--accent); }
  .runbox .out { color: var(--green); white-space: pre-wrap; margin-top: 8px;
        font-family: ui-monospace, monospace; font-size: 13px; }
  .hint { color: var(--muted); font-size: 13px; }
  @media (max-width: 760px) { .layout { grid-template-columns: 1fr; height: auto; }
        nav { max-height: 40vh; } }
</style>
</head>
<body>
<header>
  <h1>C+ <span>examples</span></h1>
  <input id="search" type="search" placeholder="Search name, path, description...">
  <select id="category"><option value="">All categories</option></select>
  <span class="hint" id="count"></span>
</header>
<div class="layout">
  <nav id="list"></nav>
  <main id="view"><p class="hint">Pick an example on the left.</p></main>
</div>
<script>
const DATA = __DATA__;
const KEYWORDS = __KEYWORDS__;
const state = { active: null };

function esc(s) {
  return s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
}

function highlight(code) {
  const pattern = new RegExp(
    "(\\\\/\\\\*[\\\\s\\\\S]*?\\\\*\\\\/|\\\\/\\\\/[^\\\\n]*)" +      // comments
    "|(\\"(?:\\\\.|[^\\"\\\\\\\\])*\\"|'(?:\\\\.|[^'\\\\\\\\])*')" + // strings
    "|\\\\b(" + KEYWORDS.join("|") + ")\\\\b" +                       // keywords
    "|\\\\b(0x[0-9a-fA-F]+|\\\\d+(?:\\\\.\\\\d+)?[uUlLfF]*)\\\\b", "g");
  let out = "";
  let last = 0;
  let m;
  while ((m = pattern.exec(code)) !== null) {
    out += esc(code.slice(last, m.index));
    if (m[1]) out += '<span class="tok-c">' + esc(m[1]) + "</span>";
    else if (m[2]) out += '<span class="tok-s">' + esc(m[2]) + "</span>";
    else if (m[3]) out += '<span class="tok-k">' + esc(m[3]) + "</span>";
    else if (m[4]) out += '<span class="tok-n">' + esc(m[4]) + "</span>";
    else out += esc(m[0]);
    last = m.index + m[0].length;
  }
  out += esc(code.slice(last));
  return out;
}

function categories() {
  return [...new Set(DATA.map(d => d.category))].sort();
}

function renderList() {
  const q = document.getElementById("search").value.toLowerCase();
  const cat = document.getElementById("category").value;
  const list = document.getElementById("list");
  list.innerHTML = "";
  let lastCat = "";
  DataFiltered(q, cat).forEach(item => {
    if (item.category !== lastCat) {
      lastCat = item.category;
      const g = document.createElement("div");
      g.className = "group";
      g.textContent = item.category;
      list.appendChild(g);
    }
    const b = document.createElement("button");
    b.className = "item" + (state.active === item.path ? " active" : "");
    b.innerHTML = esc(item.name) + "<small>" + esc(item.path) + "</small>";
    b.onclick = () => { state.active = item.path; renderList(); renderView(item); };
    list.appendChild(b);
  });
  if (!list.children.length) list.innerHTML = '<div class="group">No matches</div>';
  document.getElementById("count").textContent =
    DataFiltered(q, cat).length + " / " + DATA.length + " examples";
}

function DataFiltered(q, cat) {
  return DATA.filter(d => (cat === "" || d.category === cat) &&
    (q === "" || (d.name + " " + d.path + " " + d.description).toLowerCase().includes(q)));
}

function renderView(item) {
  const view = document.getElementById("view");
  view.innerHTML = `
    <div class="meta">
      <span class="pill">${esc(item.category)}</span>
      <h2>${esc(item.name)}</h2>
      <div class="path">${esc(item.path)}</div>
      <p>${esc(item.description || "C+ example.")}</p>
    </div>
    <div class="toolbar">
      <button class="action" id="copy">Copy</button>
      <button class="action" id="edit">Edit</button>
      <button class="action primary" id="run">Run</button>
      <span class="hint">Run shows the exact command and the recorded proof output.</span>
    </div>
    <pre id="code">${highlight(item.source)}</pre>
    <div id="runpanel"></div>`;
  document.getElementById("copy").onclick = async () => {
    try { await navigator.clipboard.writeText(item.source); }
    catch (e) { const t = document.createElement("textarea");
      t.value = item.source; document.body.appendChild(t); t.select();
      document.execCommand("copy"); t.remove(); }
    document.getElementById("copy").textContent = "Copied";
    setTimeout(() => { const b = document.getElementById("copy");
      if (b) b.textContent = "Copy"; }, 1200);
  };
  document.getElementById("edit").onclick = () => startEdit(item, view);
  document.getElementById("run").onclick = () => {
    const panel = document.getElementById("runpanel");
    panel.innerHTML = `<div class="runbox">
      <div><b>Build</b> <code>${esc(item.build)}</code></div>
      <div style="margin-top:6px"><b>Run</b> <code>${esc(item.run)}</code></div>
      <div class="out">${esc(item.proof || "No recorded proof line yet. Run `sh examples/apps/run.sh`.")}</div>
    </div>`;
  };
}

function startEdit(item, view) {
  view.innerHTML = `
    <div class="meta"><span class="pill">${esc(item.category)}</span>
      <h2>${esc(item.name)} <span class="hint">(editing)</span></h2>
      <div class="path">${esc(item.path)}</div></div>
    <div class="toolbar">
      <button class="action primary" id="save">Save copy</button>
      <button class="action" id="cancel">Cancel</button>
      <span class="hint">Edits stay in the browser; use “Save copy” to download a .cp file.</span>
    </div>
    <textarea class="editor" id="editor"></textarea>`;
  const editor = document.getElementById("editor");
  editor.value = item.source;
  document.getElementById("cancel").onclick = () => renderView(item);
  document.getElementById("save").onclick = () => {
    const blob = new Blob([editor.value], { type: "text/plain" });
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = item.name + ".cp";
    a.click();
    URL.revokeObjectURL(a.href);
  };
}

function boot() {
  const sel = document.getElementById("category");
  categories().forEach(c => {
    const o = document.createElement("option");
    o.value = c; o.textContent = c; sel.appendChild(o);
  });
  document.getElementById("search").oninput = renderList;
  sel.onchange = renderList;
  renderList();
  if (DATA.length) { state.active = DATA[0].path; renderList(); renderView(DATA[0]); }
}
boot();
</script>
</body>
</html>
"""


def main() -> None:
    items = collect()
    # `\u003c` is the same string to JSON.parse but can never spell `</script>`
    # and close the inline script block early.
    payload = json.dumps(items, ensure_ascii=False).replace("<", "\\u003c")
    page = PAGE.replace("__DATA__", payload).replace(
        "__KEYWORDS__", json.dumps(KEYWORDS).replace("<", "\\u003c")
    )
    OUT.write_text(page, encoding="utf-8")
    total_lines = sum(item["source"].count("\n") for item in items)
    print(
        f"wrote {OUT.relative_to(ROOT.parent.parent)} "
        f"({len(items)} examples, {total_lines} source lines, "
        f"{OUT.stat().st_size // 1024} KiB)"
    )


if __name__ == "__main__":
    main()

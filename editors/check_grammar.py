#!/usr/bin/env python3
"""Validate the C+ editor grammars and catch drift from the compiler.

The TextMate grammar in editors/textmate/cplus.tmLanguage.json is the authoring
copy.  The Sublime Text grammar in editors/sublime/cplus.tmLanguage is a
generated XML plist of it.  This script:

  * parses every editor JSON file and the Sublime plist;
  * regenerates the plist in memory and fails if it differs from the file on disk;
  * extracts the C+ keyword spellings from compiler/LangFeatures.h and
    compiler/Sema/CPlusLexer.{h,cpp}, plus the spec's contextual keywords, and
    asserts the grammar lists every one of them;
  * extracts the punctuators from CPlusLexer.cpp's kPunctuators table and
    asserts the grammar's operator rule lists every one of them;
  * checks language-configuration.json covers brackets, auto-closing pairs and
    both comment styles.

Usage:
  python3 editors/check_grammar.py              # check, exit 0/1
  python3 editors/check_grammar.py --write-sublime  # regenerate the Sublime plist
"""

from __future__ import annotations

import json
import plistlib
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EDITORS = ROOT / "editors"
TEXTMATE = EDITORS / "textmate"
SUBLIME = EDITORS / "sublime"

# Contextual words the spec defines (spec DEC-1, CLS-1, CLS-5) that are matched
# by the rewriter/lowering passes rather than declared in LangFeatures.h.
CONTEXTUAL_KEYWORDS = {
    "defer": "spec CTL-1 (scope-exit statement)",
    "template": "spec CLS-5",
    "typename": "spec CLS-5",
    "auto": "spec DEC-3",
    "this": "spec CLS-1",
}

FAILURES: list[str] = []


def ok(message: str) -> None:
    print(f"  ok   {message}")


def fail(message: str) -> None:
    print(f"  FAIL {message}")
    FAILURES.append(message)


def load_json(path: Path):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except Exception as exc:  # noqa: BLE001 - report the parse error verbatim
        fail(f"{path.relative_to(ROOT)}: invalid JSON: {exc}")
        return None


def expected_sublime(textmate: dict) -> dict:
    out = {}
    for key, value in textmate.items():
        if key == "$schema":
            continue
        out[key] = value
        if key == "scopeName":
            out["fileTypes"] = ["cp", "hp"]
    return out


def walk_patterns(node, strings: list[str]) -> None:
    if isinstance(node, dict):
        for key, value in node.items():
            if key in ("match", "begin", "end") and isinstance(value, str):
                strings.append(value)
            else:
                walk_patterns(value, strings)
    elif isinstance(node, list):
        for item in node:
            walk_patterns(item, strings)


def regex_tokens(grammar: dict) -> list[str]:
    strings: list[str] = []
    walk_patterns(grammar.get("patterns", []), strings)
    walk_patterns(grammar.get("repository", {}), strings)
    return strings


def has_word(regexes: list[str], word: str) -> bool:
    pattern = re.compile(
        r"(?<![A-Za-z0-9_$])" + re.escape(word) + r"(?![A-Za-z0-9_$])"
    )
    return any(pattern.search(rx) for rx in regexes)


def operator_regexes(grammar: dict) -> list[str]:
    """The `match` regexes of rules whose scope is keyword.operator.cplus."""
    found: list[str] = []

    def walk(node) -> None:
        if isinstance(node, dict):
            if node.get("name") == "keyword.operator.cplus" and isinstance(node.get("match"), str):
                found.append(node["match"])
            for value in node.values():
                walk(value)
        elif isinstance(node, list):
            for item in node:
                walk(item)

    walk(grammar.get("repository", {}))
    return found


def namespace_body(text: str, name: str) -> str:
    """Return the text inside `namespace <name> { ... }`, or "" if absent."""
    start = re.search(r"namespace\s+" + re.escape(name) + r"\s*\{", text)
    if not start:
        return ""
    depth = 0
    for index in range(start.end() - 1, len(text)):
        if text[index] == "{":
            depth += 1
        elif text[index] == "}":
            depth -= 1
            if depth == 0:
                return text[start.end() : index]
    return ""


def string_constants(text: str) -> list[tuple[str, str]]:
    return re.findall(r'\b(\w+)\s*=\s*"([^"]+)"', text)


def source_keywords() -> dict[str, str]:
    """Keyword spellings the compiler sources define, with their origin."""
    found: dict[str, str] = {}
    lang_features = ROOT / "compiler" / "LangFeatures.h"
    lexer_h = ROOT / "compiler" / "Sema" / "CPlusLexer.h"
    lexer_cpp = ROOT / "compiler" / "Sema" / "CPlusLexer.cpp"

    if not lang_features.exists():
        fail(f"compiler source missing: {lang_features.relative_to(ROOT)}")
    else:
        text = lang_features.read_text(encoding="utf-8")
        kw_body = namespace_body(text, "kw")
        if not kw_body:
            fail("compiler/LangFeatures.h has no `namespace kw` block")
        for name, value in string_constants(kw_body):
            if re.fullmatch(r"[a-z_][a-z0-9_]*", value):
                found[value] = f"{lang_features.relative_to(ROOT)} ({name})"
        rest = text.replace(kw_body, "")
        for name, value in string_constants(rest):
            if re.search(r"(?:Attr|Keyword)$", name) and re.fullmatch(r"[a-z_][a-z0-9_]*", value):
                found[value] = f"{lang_features.relative_to(ROOT)} ({name})"

    for path in (lexer_h, lexer_cpp):
        if not path.exists():
            fail(f"compiler source missing: {path.relative_to(ROOT)}")
            continue
        text = path.read_text(encoding="utf-8")
        for name, value in string_constants(text):
            if re.search(r"Keyword$", name) and re.fullmatch(r"[a-z_][a-z0-9_]*", value):
                found.setdefault(value, f"{path.relative_to(ROOT)} ({name})")
    return found


def lexer_punctuators() -> list[str]:
    path = ROOT / "compiler" / "Sema" / "CPlusLexer.cpp"
    if not path.exists():
        fail("compiler/Sema/CPlusLexer.cpp is missing")
        return []
    text = path.read_text(encoding="utf-8")
    match = re.search(r"kPunctuators\s*\[\s*\]\s*=\s*\{(.*?)\};", text, re.S)
    if not match:
        fail("kPunctuators table not found in compiler/Sema/CPlusLexer.cpp")
        return []
    return re.findall(r'"((?:\\.|[^"\\])*)"', match.group(1))


def main() -> int:
    write_sublime = "--write-sublime" in sys.argv[1:]

    tm_path = TEXTMATE / "cplus.tmLanguage.json"
    lc_path = TEXTMATE / "language-configuration.json"
    pkg_path = TEXTMATE / "package.json"
    sub_path = SUBLIME / "cplus.tmLanguage"

    grammar = load_json(tm_path)
    language_config = load_json(lc_path)
    package = load_json(pkg_path)

    if grammar is not None:
        ok(f"{tm_path.relative_to(ROOT)} parses")
        if grammar.get("scopeName") == "source.cplus":
            ok("textmate grammar scope is source.cplus")
        else:
            fail(f"textmate grammar scopeName is {grammar.get('scopeName')!r}, expected 'source.cplus'")
        bad = []
        for regex in regex_tokens(grammar):
            try:
                re.compile(regex)
            except re.error as exc:
                bad.append(f"{regex!r}: {exc}")
        if bad:
            for item in bad:
                fail(f"textmate regex does not compile: {item}")
        else:
            ok("all textmate regexes compile")
    else:
        grammar = {"patterns": [], "repository": {}}

    if language_config is not None:
        ok(f"{lc_path.relative_to(ROOT)} parses")
        comments = language_config.get("comments", {})
        if comments.get("lineComment") == "//" and comments.get("blockComment") == ["/*", "*/"]:
            ok("language configuration declares // and /* */ comments")
        else:
            fail(f"language configuration comments are {comments!r}")
        brackets = [tuple(pair) for pair in language_config.get("brackets", [])]
        if {("(", ")"), ("[", "]"), ("{", "}")} <= set(brackets):
            ok("language configuration declares (), [] and {} brackets")
        else:
            fail(f"language configuration brackets are {brackets!r}")
        closing = {(pair.get("open"), pair.get("close")) for pair in language_config.get("autoClosingPairs", [])}
        missing = {("(", ")"), ("[", "]"), ("{", "}"), ('"', '"')} - closing
        if missing:
            fail(f"autoClosingPairs is missing {sorted(missing)!r}")
        else:
            ok("language configuration auto-closes (), [], {}, and double quotes")
        rules = language_config.get("indentationRules", {})
        if rules.get("increaseIndentPattern") and rules.get("decreaseIndentPattern"):
            ok("language configuration indentation rules are present")
        else:
            fail("language configuration indentationRules are incomplete")

    if package is not None:
        ok(f"{pkg_path.relative_to(ROOT)} parses")
        contributes = package.get("contributes", {})
        languages = contributes.get("languages", [])
        grammars = contributes.get("grammars", [])
        lang = languages[0] if languages else {}
        gram = grammars[0] if grammars else {}
        if lang.get("id") == "cplus" and {".cp", ".hp"} <= set(lang.get("extensions", [])):
            ok("extension manifest registers language cplus for .cp and .hp")
        else:
            fail(f"extension manifest language contribution is {lang!r}")
        grammar_file = TEXTMATE / Path(gram.get("path", "")).name
        config_file = TEXTMATE / Path(lang.get("configuration", "")).name
        if gram.get("scopeName") == "source.cplus" and grammar_file.exists():
            ok("extension manifest grammar path and scopeName resolve")
        else:
            fail(f"extension manifest grammar contribution is {gram!r}")
        if lang.get("configuration") and config_file.exists():
            ok("extension manifest language configuration path resolves")
        else:
            fail(f"extension manifest language configuration is {lang.get('configuration')!r}")

    if write_sublime:
        SUBLIME.mkdir(parents=True, exist_ok=True)
        sub_path.write_bytes(plistlib.dumps(expected_sublime(grammar), fmt=plistlib.FMT_XML, sort_keys=False))
        ok(f"rewrote {sub_path.relative_to(ROOT)}")

    if not sub_path.exists():
        fail(f"{sub_path.relative_to(ROOT)} is missing")
    else:
        try:
            sublime = plistlib.loads(sub_path.read_bytes())
        except Exception as exc:  # noqa: BLE001
            fail(f"{sub_path.relative_to(ROOT)}: invalid XML plist: {exc}")
            sublime = None
        if sublime is not None:
            ok(f"{sub_path.relative_to(ROOT)} parses as an XML plist")
            if sublime.get("scopeName") == "source.cplus":
                ok("sublime grammar scope is source.cplus")
            else:
                fail(f"sublime grammar scopeName is {sublime.get('scopeName')!r}")
            if sublime.get("fileTypes") == ["cp", "hp"]:
                ok("sublime grammar fileTypes are cp, hp")
            else:
                fail(f"sublime grammar fileTypes are {sublime.get('fileTypes')!r}, expected ['cp', 'hp']")
            if sublime == expected_sublime(grammar):
                ok("sublime grammar matches editors/textmate/cplus.tmLanguage.json")
            else:
                fail(
                    "sublime grammar is out of sync with editors/textmate/cplus.tmLanguage.json; "
                    "regenerate with: python3 editors/check_grammar.py --write-sublime"
                )

    regexes = regex_tokens(grammar)
    keywords = source_keywords()
    missing_keywords = sorted(word for word in keywords if not has_word(regexes, word))
    if keywords and not missing_keywords:
        ok(f"grammar lists all {len(keywords)} keywords from LangFeatures.h and CPlusLexer: {', '.join(sorted(keywords))}")
    for word in missing_keywords:
        fail(f"grammar is missing compiler keyword {word!r} ({keywords[word]})")
    missing_contextual = sorted(word for word in CONTEXTUAL_KEYWORDS if not has_word(regexes, word))
    if missing_contextual:
        for word in missing_contextual:
            fail(f"grammar is missing contextual keyword {word!r} ({CONTEXTUAL_KEYWORDS[word]})")
    else:
        ok(f"grammar lists all {len(CONTEXTUAL_KEYWORDS)} contextual keywords: {', '.join(sorted(CONTEXTUAL_KEYWORDS))}")

    punctuators = lexer_punctuators()
    operators = operator_regexes(grammar)
    missing_ops = [
        op
        for op in punctuators
        if not any(re.compile(rx).fullmatch(op) for rx in operators)
    ]
    if punctuators and not missing_ops:
        ok(f"grammar operator rule lists all {len(punctuators)} lexer punctuators")
    for op in missing_ops:
        fail(f"grammar operator rule is missing lexer punctuator {op!r}")

    if FAILURES:
        print(f"\nFAIL editors grammar check: {len(FAILURES)} problem(s)")
        return 1
    print("\nPASS editors grammar check")
    return 0


if __name__ == "__main__":
    sys.exit(main())

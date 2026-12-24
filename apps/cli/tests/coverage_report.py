#!/usr/bin/env python3
"""Map llvm-cov line counts through the preprocessed C+ #line directives."""
import os
import re
import subprocess
import sys

root, cov_dir, llvm_cov = sys.argv[1], sys.argv[2], sys.argv[3]
tools = ["bgrep", "bfd", "bdu"]
line_directive = re.compile(r'^#\s+(\d+)\s+"([^"]+)"')
show_line = re.compile(r'^\s*(\d+)\|([^|]*)\|')
covered_lines = {}   # orig_file -> set(lineno) that executed
executable = {}      # orig_file -> set(lineno) with a coverage region

for tool in tools:
    ipath = os.path.join(cov_dir, tool + ".i")
    if not os.path.exists(ipath):
        continue
    # Physical .i line -> (original file, original line)
    mapping = {}
    cur_file = None
    cur_line = 1
    with open(ipath, "r", errors="replace") as fh:
        for physical, text in enumerate(fh, 1):
            m = line_directive.match(text)
            if m:
                cur_line = int(m.group(1))
                cur_file = m.group(2)
                mapping[physical] = (cur_file, cur_line)
                continue
            if cur_file is not None:
                mapping[physical] = (cur_file, cur_line)
                cur_line += 1
    binary = os.path.join(cov_dir, tool + ".cov")
    profile = os.path.join(cov_dir, tool + ".profdata")
    out = subprocess.run(
        [llvm_cov, "show", binary, "-instr-profile=" + profile,
         "-show-line-counts", "-show-regions=false"],
        capture_output=True, text=True)
    for text in out.stdout.splitlines():
        m = show_line.match(text)
        if not m:
            continue
        physical = int(m.group(1))
        count_text = m.group(2).strip()
        if count_text == "":
            continue
        if physical not in mapping:
            continue
        orig_file, orig_line = mapping[physical]
        norm = orig_file.replace("\\", "/")
        if norm.startswith(root + "/"):
            norm = norm[len(root) + 1:]
        if norm.startswith("./"):
            norm = norm[2:]
        if "/apps/cli/" not in "/" + norm and not norm.startswith("apps/cli/"):
            continue
        if not (norm.endswith(".cp") or norm.endswith(".hp")):
            continue
        executable.setdefault(norm, set()).add(orig_line)
        try:
            count = int(count_text)
        except ValueError:
            count = 0
        if count > 0:
            covered_lines.setdefault(norm, set()).add(orig_line)

total = 0
covered = 0
uncovered_all = []
print("C+ source line coverage (apps/cli):")
for path in sorted(executable):
    lines = executable[path]
    cov = covered_lines.get(path, set())
    hit = len(lines & cov)
    total += len(lines)
    covered += hit
    pct = (100.0 * hit / len(lines)) if lines else 100.0
    print("  %-32s %4d/%-4d %6.2f%%" % (path, hit, len(lines), pct))
    for ln in sorted(lines - cov):
        uncovered_all.append("%s:%d" % (path, ln))
overall = (100.0 * covered / total) if total else 100.0
print("TOTAL %d/%d lines covered (%.2f%%)" % (covered, total, overall))
if uncovered_all:
    print("UNCOVERED " + " ".join(uncovered_all))
sys.exit(0 if not uncovered_all else 1)

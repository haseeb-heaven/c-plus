#!/usr/bin/env python3
"""CI supply-chain and anti-weakening policy check (issue #441, Phase 3.5/4).

Checks every workflow under .github/workflows:
  * a permissions block is declared and no workflow uses `write-all`;
  * `contents: write` / `pages: write` / `id-token: write` appear only in the
    allow-listed release/pages workflows (least privilege);
  * no step or job uses `continue-on-error: true` (a failing required check
    must block);
  * no action is referenced from a mutable branch ref (e.g. @main);
  * the required gate steps recorded in ci_required.json are still present in
    each workflow (removing or weakening a gate fails the policy gate);
  * gate workflows do not carry `|| true`, `if: false` or `--legacy-c` to
    convert a failure into a pass.

Action refs pinned only by tag (e.g. @v4) are counted and reported as a
residual supply-chain item; they are not silently called pinned.

Exit code: 0 when the policy passes, 1 otherwise.
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
WF = os.path.join(ROOT, ".github", "workflows")


def main():
    with open(os.path.join(HERE, "ci_required.json"), encoding="utf-8") as f:
        required = json.load(f)
    failures = []
    warnings = []
    inventory = {"workflows": [], "action_refs": [], "pinned_sha": 0, "tag_only": 0}

    if not os.path.isdir(WF):
        print("FAIL: .github/workflows is missing")
        return 1

    for name in sorted(os.listdir(WF)):
        if not name.endswith((".yml", ".yaml")):
            continue
        path = os.path.join(WF, name)
        text = open(path, encoding="utf-8").read()
        lines = text.splitlines()
        wf = {"file": name, "permissions": False, "actions": []}

        if re.search(r"(?m)^\s*permissions:\s*$", text):
            wf["permissions"] = True
        if not wf["permissions"]:
            failures.append("%s: no permissions block (least privilege not declared)" % name)
        if re.search(r"(?m)^\s*permissions:\s*write-all\b", text):
            failures.append("%s: uses permissions: write-all" % name)
        for line in lines:
            s = line.strip()
            if s.startswith("#"):
                continue
            if re.match(r"^(permissions:)?\s*(contents|pages|id-token|packages|actions|checks|pull-requests):\s*write\b", s):
                if name not in required["write_permission_workflows"]:
                    failures.append("%s: write permission '%s' outside allow-listed release/pages workflows"
                                    % (name, s))
            if re.search(r"\bcontinue-on-error:\s*true\b", s):
                failures.append("%s: continue-on-error: true weakens a check" % name)
            if re.search(r"\bif:\s*false\b", s):
                failures.append("%s: unconditionally disabled step/job (if: false)" % name)

        for m in re.finditer(r"(?m)^\s*-?\s*uses:\s*([^\s#]+)", text):
            ref = m.group(1).strip("'\"")
            if ref.startswith("./") or ref.startswith("docker://"):
                continue
            wf["actions"].append(ref)
            inventory["action_refs"].append({"workflow": name, "ref": ref})
            if "@" not in ref:
                failures.append("%s: action without ref: %s" % (name, ref))
                continue
            action, version = ref.rsplit("@", 1)
            if re.fullmatch(r"[0-9a-f]{40}", version):
                inventory["pinned_sha"] += 1
            elif version in ("main", "master", "HEAD") or version.startswith("refs/"):
                failures.append("%s: action %s uses mutable ref %s" % (name, action, version))
            else:
                inventory["tag_only"] += 1
                warnings.append("%s: action %s pinned by tag only (%s), not an immutable SHA"
                                % (name, action, version))

        if name in ("safety-gates.yml", "safety-campaign.yml"):
            for pat, why in [
                (r"\|\|\s*true\b", "swallows a failing command with || true"),
                (r"--legacy-c\b", "--legacy-c disables C+ safety analysis"),
                (r"--no-werror\b", "--no-werror turns a required diagnostic into a warning"),
            ]:
                for i, line in enumerate(lines, 1):
                    if line.strip().startswith("#"):
                        continue
                    if re.search(pat, line):
                        failures.append("%s:%d: %s" % (name, i, why))

        inventory["workflows"].append(wf)

    for wf_name, tokens in required["workflow_tokens"].items():
        path = os.path.join(WF, wf_name)
        if not os.path.isfile(path):
            failures.append("required workflow %s is missing" % wf_name)
            continue
        text = open(path, encoding="utf-8").read()
        for token in tokens:
            if token not in text:
                failures.append("%s: required step/capability '%s' is missing" % (wf_name, token))

    # Dependency/license inventory presence (recorded, not a claim of audit).
    notices = os.path.join(ROOT, "THIRD_PARTY_NOTICES.md")
    if not os.path.isfile(notices) or os.path.getsize(notices) == 0:
        failures.append("THIRD_PARTY_NOTICES.md is missing or empty")
    third_party = os.path.join(ROOT, "third_party")
    deps = sorted(d for d in os.listdir(third_party)
                  if os.path.isdir(os.path.join(third_party, d))) if os.path.isdir(third_party) else []
    inventory["third_party_directories"] = deps

    print("ci policy: %d workflow(s) inspected, %d action refs (%d sha-pinned, %d tag-only)"
          % (len(inventory["workflows"]), len(inventory["action_refs"]),
             inventory["pinned_sha"], inventory["tag_only"]))
    print("ci policy: third_party inventory: %s" % ", ".join(deps))
    for w in warnings:
        print("WARN: " + w)
    for f in failures:
        print("FAIL: " + f)

    report_dir = os.path.join(ROOT, "build", "safety-qualification")
    if os.path.isdir(report_dir):
        with open(os.path.join(report_dir, "ci-policy.json"), "w", encoding="utf-8") as f:
            json.dump({"inventory": inventory, "warnings": warnings, "failures": failures},
                      f, indent=2)

    if failures:
        print("CI policy gate: FAIL (%d finding(s))" % len(failures))
        return 1
    print("CI policy gate: PASS (%d advisory warning(s))" % len(warnings))
    return 0


if __name__ == "__main__":
    sys.exit(main())

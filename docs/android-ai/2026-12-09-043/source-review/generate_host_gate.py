#!/usr/bin/env python3
"""Extract the current Android bootstrap's portable host run steps.

The generated Bash script requires no YAML parser. Regeneration uses PyYAML,
which is already available on this preparation host. No tests run during
generation. A workflow hash prevents accidentally running a stale extraction.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shlex

import yaml


WORKFLOW = Path(".github/workflows/build-android.yml")
SETUP_ACTIONS = {"actions/checkout", "actions/setup-java"}
PACKAGING_BOUNDARY = "actions/download-artifact"


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def portable_steps(document):
    steps = document["jobs"]["bootstrap"]["steps"]
    selected, setup = [], []
    for index, step in enumerate(steps):
        action = step.get("uses", "").split("@", 1)[0]
        if action == PACKAGING_BOUNDARY:
            if not selected:
                raise ValueError("The packaging boundary precedes every host gate")
            return selected, setup, steps[index:]
        if action:
            if action not in SETUP_ACTIONS:
                raise ValueError("Review an unfamiliar pre-packaging action: " + action)
            setup.append(step["uses"])
            continue
        unexpected = set(step) - {"name", "run", "shell"}
        if unexpected:
            raise ValueError("Review host-step options before extraction: " + str(step))
        if step.get("shell", "bash") != "bash":
            raise ValueError("Only the workflow's Bash host steps are supported")
        if not isinstance(step.get("name"), str) or not isinstance(step.get("run"), str):
            raise ValueError("Expected a named portable run step: " + str(step))
        run = step["run"]
        if "${{" in run:
            raise ValueError("Host command needs a GitHub expression: " + step["name"])
        if re.search(r"(?m)(?:^|[;&|]\s*)\s*(?:sudo|apt(?:-get)?|sdkmanager|gradle|adb|curl|wget)\b", run):
            raise ValueError("Review a nonportable host command: " + step["name"])
        selected.append(step)
    raise ValueError("Could not find the expected Android-packaging boundary")


HEADER = r'''#!/usr/bin/env bash
# Generated from .github/workflows/build-android.yml by generate_host_gate.py.
# The workflow's host commands are retained in order; each runs in its own
# subshell, matching Actions step isolation. Direct /tmp outputs share one
# unique local directory. Bare javac uses the existing Java 17 compatibility
# strategy, including the stripped JDK 21 compiler-module fallback.
# Usage: bash host-gate.sh [--check] [repository-root]
# --check checks source/prerequisites only and does not execute any test.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1
bore_host_gate_check=0
if [[ "${1:-}" == "--check" ]]; then
  bore_host_gate_check=1
  shift
fi
if [[ $# -gt 1 ]]; then
  printf '%s\n' 'Usage: bash host-gate.sh [--check] [repository-root]' >&2
  exit 2
fi
bore_host_gate_repo="${1:-.}"
cd "$bore_host_gate_repo"
if [[ ! -f .github/workflows/build-android.yml ]]; then
  printf '%s\n' 'Run from the repository root or pass it as the final argument.' >&2
  exit 2
fi
python3 -B - .github/workflows/build-android.yml __WORKFLOW_SHA__ <<'BORE_WORKFLOW_CHECK'
import hashlib
from pathlib import Path
import sys
if sys.flags.optimize:
    raise SystemExit("Host assertions require Python without optimization")
actual = hashlib.sha256(Path(sys.argv[1]).read_bytes()).hexdigest()
if actual != sys.argv[2]:
    raise SystemExit("Workflow changed; regenerate host-gate.sh before running")
print("Host workflow SHA-256:", actual, flush=True)
BORE_WORKFLOW_CHECK
for bore_host_gate_asset in assets/SONGS.BIN assets/songs.inc assets/dsmusic.bin; do
  if [[ ! -f "$bore_host_gate_asset" ]]; then
    printf 'Required fixture source is missing: %s\n' "$bore_host_gate_asset" >&2
    exit 2
  fi
done
bore_host_gate_javac() {
  if command -v javac >/dev/null 2>&1; then
    command javac --release 17 "$@"
  else
    command java -XX:-UsePerfData -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 "$@"
  fi
}
printf 'Host source checkout: %s\n' "$(git rev-parse HEAD)"
printf '%s\n' 'The gate tests the current working tree; exact input hashes are recorded separately.'
java -version
bore_host_gate_javac -version
cc --version
if [[ "$bore_host_gate_check" == 1 ]]; then
  printf '%s\n' 'Prepared __STEP_COUNT__ portable host steps; no tests executed.'
  printf '%s\n' 'Android SDK/NDK, APK assembly and installed runtime remain CI gates.'
  exit 0
fi
# The fixed /tmp template contains no spaces. The unquoted variable expansions
# replacing the workflow's original bare /tmp paths therefore keep one token.
bore_host_gate_work=$(mktemp -d /tmp/bore43-host-gate.XXXXXX)
printf 'HOST_GATE_ARTIFACTS=%s\n' "$bore_host_gate_work"
trap 'bore_host_gate_exit=$?; printf "HOST_GATE_EXIT=%s\nHOST_GATE_ARTIFACTS=%s\n" "$bore_host_gate_exit" "$bore_host_gate_work"' EXIT
'''


def render(selected, workflow_sha):
    parts = [HEADER.replace("__WORKFLOW_SHA__", shlex.quote(workflow_sha))
                   .replace("__STEP_COUNT__", str(len(selected)))]
    for index, step in enumerate(selected, 1):
        run = step["run"].rstrip()
        run = re.sub(r"(?m)^(\s*)javac(?=\s)", r"\1bore_host_gate_javac", run)
        if re.search(r"(?<![\w])javac\b", run):
            raise ValueError("Review an unadapted javac invocation: " + step["name"])
        run = run.replace("/tmp/", "${bore_host_gate_work}/")
        label = f"Host step {index}/{len(selected)}: {step['name']}"
        parts.extend(["\nprintf '%s\\n' " + shlex.quote(label) + "\n(\n",
                      "\n".join("  " + line for line in run.splitlines()) + "\n)\n"])
    parts.append("\nprintf '%s\\n' " + shlex.quote(f"HOST GATE PASS: {len(selected)} portable workflow steps.") + "\n")
    parts.append("printf '%s\\n' 'Android SDK/NDK, APK assembly and installed runtime remain CI gates.'\n")
    return "".join(parts)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    raw = (args.repo.resolve() / WORKFLOW).read_bytes()
    selected, setup, ci_only = portable_steps(yaml.safe_load(raw))
    script = render(selected, sha(raw))
    output = args.output.resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(script)
    output.chmod(0o755)
    manifest = {
        "status": "prepared; no tests executed during generation",
        "workflow": WORKFLOW.as_posix(),
        "workflow_sha256": sha(raw),
        "generated_script_sha256": sha(script.encode()),
        "host_step_count": len(selected),
        "host_steps": [{"name": step["name"], "workflow_run_sha256": sha(step["run"].encode())}
                       for step in selected],
        "setup_actions_replaced_by_local_prerequisites": setup,
        "remaining_ci_steps": [step.get("name", step.get("uses")) for step in ci_only],
        "adaptations": [
            "Isolate each run step in a Bash subshell with errexit and pipefail",
            "Replace direct bare javac with --release 17, or existing compiler-module -source 17 -target 17 fallback",
            "Relocate direct /tmp paths into one unique retained directory",
            "Disable Python bytecode writes and reject optimized Python",
            "Reject execution if the workflow hash differs from this extraction",
        ],
        "scope": "Portable host checks only; Android SDK/NDK, APK assembly and installed runtime remain CI gates",
    }
    manifest_path = output.with_name(output.stem + "-manifest.json")
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"Prepared {len(selected)} host steps: {output}")
    print(f"Extraction manifest: {manifest_path}")
    print("No tests executed. Android package and runtime gates remain in CI.")


if __name__ == "__main__":
    main()

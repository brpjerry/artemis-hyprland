#!/usr/bin/env bash
set -euo pipefail

if [[ "$(id -u)" -eq 0 ]]; then
  echo "check.sh must run as an unprivileged user" >&2
  exit 1
fi

set +e
output="$(QT_QPA_PLATFORM=offscreen artemis --version 2>&1)"
rc=$?
set -e

printf '%s\n' "$output"
if (( rc != 0 )); then
  echo "artemis --version failed with exit code ${rc}" >&2
  exit "$rc"
fi
if ! grep -Eq '^Artemis [0-9]' <<< "$output"; then
  echo "artemis --version did not report an Artemis version" >&2
  exit 1
fi

#!/usr/bin/env bash
set -euo pipefail

if [[ "$(id -u)" -eq 0 ]]; then
  echo "check.sh must run as an unprivileged user" >&2
  exit 1
fi

output="$(QT_QPA_PLATFORM=offscreen artemis --version)"
echo "artemis --version: ${output}"
if [[ -z "$output" ]]; then
  echo "artemis --version produced empty output" >&2
  exit 1
fi

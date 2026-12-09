#!/usr/bin/env bash
set -Eeuo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
find source-overlay -type f -print0 | sort -z | xargs -0 sha256sum > SOURCE-OVERLAY-SHA256SUMS.txt
sha256sum -c SOURCE-OVERLAY-SHA256SUMS.txt

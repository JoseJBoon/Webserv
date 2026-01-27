#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/_lib.sh"

# Adjust this number if your kMaxBodySize differs.
start_server
wire="$(
  (
    printf "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 2000000\r\n\r\n"
    head -c 2000000 < /dev/zero
  ) | nc -q 1 "$HOST" "$PORT" || true
)"

ASSERT_STATUS 413 "$wire"

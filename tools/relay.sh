#!/usr/bin/env bash
# ---------------------------------------------------------------------------
# Control the FireBeetle Wi-Fi relay from Linux/macOS (Ubuntu server, WSL, Pi).
#
# Usage:
#   ./relay.sh on | off | toggle | status | pulse <sec> | timer <min>
#
# Environment:
#   RELAY_HOST  device hostname or IP   (default: relay.local)
#   RELAY_USER  web user                (default: admin)
#   RELAY_PASS  web password            (default: relay1234)
#
# Examples:
#   RELAY_HOST=192.168.1.50 ./relay.sh on
#   RELAY_HOST=192.168.1.50 ./relay.sh status
# ---------------------------------------------------------------------------
set -euo pipefail

HOST="${RELAY_HOST:-relay.local}"
USER="${RELAY_USER:-admin}"
PASS="${RELAY_PASS:-relay1234}"
BASE="http://${HOST}"

die() { echo "error: $*" >&2; exit 1; }

call() {
  curl -fsS --max-time 6 -u "${USER}:${PASS}" "${BASE}$1" \
    || die "request failed (is ${HOST} reachable and the password correct?)"
}

usage() {
  cat <<'EOF'
usage: relay.sh <command>

  on              turn the relay on
  off             turn the relay off
  toggle          flip the current state
  status          print the JSON state
  pulse <sec>     on for N seconds (1..3600), then off
  timer <min>     auto-off after N minutes (0 = disabled)

environment: RELAY_HOST (default relay.local), RELAY_USER (admin),
             RELAY_PASS (relay1234)
EOF
}

cmd="${1:-}"
case "$cmd" in
  on|off|toggle)
    call "/api/relay?state=${cmd}" >/dev/null
    echo "relay: ${cmd}"
    ;;
  status)
    if command -v jq >/dev/null 2>&1; then
      call "/api/state" | jq .
    else
      call "/api/state"
      echo
    fi
    ;;
  pulse)
    n="${2:-}"
    [[ "$n" =~ ^[0-9]+$ ]] || die "pulse needs a number of seconds"
    (( n >= 1 && n <= 3600 )) || die "seconds must be 1..3600"
    call "/api/pulse?seconds=${n}" >/dev/null
    echo "relay: on for ${n}s"
    ;;
  timer)
    n="${2:-}"
    [[ "$n" =~ ^[0-9]+$ ]] || die "timer needs a number of minutes"
    (( n <= 1440 )) || die "minutes must be 0..1440"
    call "/api/timer?minutes=${n}" >/dev/null
    echo "auto-off: ${n} min"
    ;;
  ""|-h|--help|help)
    usage
    ;;
  *)
    usage >&2
    exit 1
    ;;
esac

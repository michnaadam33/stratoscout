#!/usr/bin/env bash
# One-time setup of the Stratoscout repository.
#
# Before running:
#   1. On GitHub, fork https://github.com/RoelKroes/TBTracker-ESP32 to your account.
#   2. On GitHub, create an empty repository named "stratoscout" (no README, no license).
#
# Usage (from anywhere):
#   tools/setup-repo.sh <github-username>

set -euo pipefail

GH_USER="${1:?Usage: $0 <github-username>}"
UPSTREAM_URL="https://github.com/RoelKroes/TBTracker-ESP32.git"
FORK_URL="https://github.com/${GH_USER}/TBTracker-ESP32.git"
REPO_URL="https://github.com/${GH_USER}/stratoscout.git"
SUBMODULE_PATH="firmware/TBTracker-ESP32"
WORK_BRANCH="stratoscout-1"

cd "$(dirname "$0")/.."

# 1. Main repository
if [ ! -d .git ]; then
  git init -b main
fi
git remote get-url origin >/dev/null 2>&1 || git remote add origin "$REPO_URL"

# 2. Firmware fork as a submodule
#    (the folder name must match the sketch name, or the Arduino IDE refuses to open it)
if [ ! -e "$SUBMODULE_PATH/.git" ]; then
  git submodule add "$FORK_URL" "$SUBMODULE_PATH"
fi

# 3. Inside the fork: upstream remote + working branch
(
  cd "$SUBMODULE_PATH"
  git remote get-url upstream >/dev/null 2>&1 || git remote add upstream "$UPSTREAM_URL"
  git fetch upstream
  git checkout -B "$WORK_BRANCH"
)

git add -A
chmod +x tools/*.sh tools/*.py 2>/dev/null || true

cat <<EOF

Done.
  Main repo remote : $REPO_URL
  Firmware fork    : $FORK_URL  (submodule in $SUBMODULE_PATH)
  Upstream         : $UPSTREAM_URL
  Fork branch      : $WORK_BRANCH (your pins and settings)

Next:
  git commit -m "Initial Stratoscout repository layout"
  git push -u origin main
  (cd $SUBMODULE_PATH && git push -u origin $WORK_BRANCH)   # after you change Settings.h

See firmware/README.md for how to prepare a pull request to upstream.
EOF

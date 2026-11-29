#!/bin/sh
# commit, push and print the CI result from the build-output branch
set -e
git add -A
git commit -qm "$1

Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01MjRLzqbFyToFr5DWoz2YCc"
git push -q origin main
sha=$(git rev-parse HEAD)
for i in $(seq 1 50); do
  sleep 10
  git fetch -q -f origin build-output 2>/dev/null || continue
  git show FETCH_HEAD:status.txt | grep -q "$sha" || continue
  git show FETCH_HEAD:status.txt
  git show FETCH_HEAD:build.log | grep -iE -B3 "error|undefined|warning: (implicit)|\*\*\*" | head -40
  git show FETCH_HEAD:size.txt 2>/dev/null || true
  exit 0
done
echo timeout

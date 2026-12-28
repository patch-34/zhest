#!/bin/bash
# Only for the blank, disposable CI account. No production REAPER configuration.
set -euo pipefail
[[ "${GITHUB_ACTIONS:-}" == true && "${RUNNER_OS:-}" == macOS ]]
export ZHEST_RUN="$RUNNER_TEMP/zhest-host"
mkdir -p "$ZHEST_RUN"
cd "$ZHEST_RUN"
printf '[REAPER]\nvstpath64=%s/Library/Audio/Plug-Ins/VST3;/Library/Audio/Plug-Ins/VST3\n' "$HOME" > reaper.ini
app="$RUNNER_TEMP/REAPER.app/Contents/MacOS/REAPER"
"$app" -newinst -nosplash -cfgfile "$PWD/reaper.ini" "$GITHUB_WORKSPACE/.github/checks/reaper/session.lua" >REAPER.log 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
for i in {1..105}; do
  if [[ -f finished ]] || ! kill -0 "$pid" 2>/dev/null; then break; fi
  sleep 1
done
cat report.txt || true
if [[ ! -f finished ]]; then
  tail -25 REAPER.log
  grep -i zhest ./*ini || true
  exit 1
fi
grep -q '^PASS' finished

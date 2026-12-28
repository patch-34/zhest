#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
app="${REAPER_APP:-/Applications/REAPER.app}"
if [[ ! -x "$app/Contents/MacOS/REAPER" ]]; then
  app="$(/usr/bin/osascript -e 'POSIX path of (path to application "REAPER")' 2>/dev/null || true)"
fi
if [[ ! -x "$app/Contents/MacOS/REAPER" ]]; then
  echo "Could not find REAPER. Use Actions > Show action list > New action > Load ReaScript and run $PWD/Make_Check.lua"
  exit 1
fi
echo "Opening the ZHEST test in a new REAPER tab. The project goes to $HOME/ZHEST-Checks."
exec "$app/Contents/MacOS/REAPER" -nonewinst "$PWD/Make_Check.lua"

#!/usr/bin/env bash
# run.sh <okrun> <directory>: the test images of a directory, on this system. Each program says what held and
# what did not, and ends with `-- failures: 0 --'.
set -uo pipefail
okrun=$1
cd "$2" || exit 2
failed=0
wrong() { echo "::error::$1"; failed=1; }

for image in *.oke; do
  program=${image%.oke}
  [ "$program" = needs-later ] && continue
  echo "== $program"
  "$okrun" "./$image" > "$program.log" 2>&1; status=$?
  tr -d '\r' < "$program.log"
  [ $status = 0 ] && grep -q -- '-- failures: 0 --' "$program.log" || wrong "$program ended with $status"
done

# Linked with a later release than this one: refused before any of it runs, by the version it needs.
if [ -e needs-later.oke ]; then
  echo "== needs-later"
  "$okrun" ./needs-later.oke > needs-later.log 2>&1; status=$?
  tr -d '\r' < needs-later.log
  [ $status = 127 ] && grep -q 'needs LIBOKRT_1.9 of libokrt-1.okso' needs-later.log && ! grep -q 'it ran' needs-later.log \
    || wrong "needs-later ended with $status"
fi
exit $failed

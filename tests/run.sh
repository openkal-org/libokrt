#!/usr/bin/env bash
# run.sh <okrun> <directory>: the test images of a directory, on this system. Each program says what held and
# what did not, and ends with `-- failures: 0 --'.
set -uo pipefail
okrun=$1
script=$(cd "$(dirname "$0")" && pwd)/$(basename "$0")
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

# A program that carries the library takes part in a snapshot of what its initialisers compute: the runner finds by
# name what it reads of the C library (openkal-image docs/snapshot.md).
if [ -e small.oke ]; then
  echo "== small, for a snapshot"
  rm -rf cache; mkdir cache
  OKRUN_CACHE=$PWD/cache "$okrun" ./small.oke > /dev/null 2>&1
  for i in $(seq 100); do grep -qs '^made\|^refused' cache/*.sealing && break; sleep 0.1; done
  cat cache/*.sealing
  grep -q '^made' cache/*.sealing || wrong "no snapshot was made of small"
fi

# Linked with a later release than this one: refused before any of it runs, by the version it needs.
if [ -e needs-later.oke ]; then
  echo "== needs-later"
  "$okrun" ./needs-later.oke > needs-later.log 2>&1; status=$?
  tr -d '\r' < needs-later.log
  [ $status = 127 ] && grep -q 'needs LIBOKRT_1.9 of libokrt.okso' needs-later.log && ! grep -q 'it ran' needs-later.log \
    || wrong "needs-later ended with $status"
fi

# These images with a later release of the library (tests/versions): its file has the same name, and they run as
# they do with their own.
if [ -d later ]; then
  for image in *.oke *.okso; do
    case $image in needs-later.oke | libokrt.okso) ;; *) cp "$image" later/ ;; esac
  done
  echo "== with a later release of the library"
  bash "$script" "$okrun" later || failed=1
fi
exit $failed

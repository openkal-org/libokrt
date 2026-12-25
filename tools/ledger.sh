#!/usr/bin/env bash
# ledger.sh check|update <arch>: holds abi/ to the library of that architecture in dist/ (tools/dist.sh), to the
# headers a program sees, and to the ledger of the release before; or writes into it what is new, as of the version
# the package states. The headers are read as the units of the test program are compiled (tests/build.sh), which is
# as any program of the library is.
set -euo pipefail
cd "$(dirname "$0")/.."
usage="usage: ledger.sh check|update <arch>"
what=${1:?$usage} arch=${2:?$usage}
library=dist/libokrt/lib/$arch/libokrt-1.okso
include=dist/libokrt-dev/include
okld=$("${MCPP:-mcpp}" self env --target "$arch-openkal" --format json | jq -r .data.tools.okld)

database=$(ls -t tests/program/target/"$arch"-openkal/*/compile_commands.json 2>/dev/null | head -1) || true
[ -n "$database" ] || { echo "ledger.sh: tests/build.sh $arch comes first" >&2; exit 2; }
compiler=() next=
while IFS= read -r word; do
  if [ "$next" = output ]; then next=; continue; fi
  case $word in
    -o) next=output ;;
    -c | *.cpp | -fprebuilt-module-path=*) ;;
    *) compiler+=("$word") ;;
  esac
done < <(jq -r '[.[] | select(.file | endswith(".cpp"))][0].arguments[]' "$database")
compiler+=(-x c++)

# The C headers one by one, and the C++ library's types upon its headers (abi/types.list).
facts=(--headers)
for header in "$include"/*; do
  case ${header##*/} in c++ | unwind | aarch64 | x86_64 | i686) ;; *) facts+=("$header") ;; esac
done
while IFS= read -r line; do
  case $line in
    '#'* | '') ;;
    '<'*) for header in $line; do header=${header#<}; compiler+=(-include "${header%>}"); done ;;
    *) facts+=(--type "$line") ;;
  esac
done < abi/types.list
# The names of the functions a table holds and the library does not offer.
debug=$(ls -dt target/"$arch"-openkal/*/debug 2>/dev/null | head -1) || true
[ -z "$debug" ] || facts+=(--debug "$debug")

case $what in
  check)
    since=()
    if release=$(git describe --tags --abbrev=0 2>/dev/null); then
      before=$(mktemp -d); trap 'rm -r "$before"' EXIT
      git archive "$release" abi | tar -x -C "$before"
      since=(--since "$before/abi")
    fi
    "$okld" abi check abi "$library" "${since[@]}" "${facts[@]}" -- "${compiler[@]}"
    echo "abi/ states $library${release:+, and nothing that $release stated has changed}" ;;
  update)
    "$okld" abi update abi "$library" --version "$(sed -n 's/^version *= *"\(.*\)"/\1/p' mcpp.toml | head -1)" \
            "${facts[@]}" -- "${compiler[@]}" ;;
  *) echo "$usage" >&2; exit 2 ;;
esac

#!/usr/bin/env bash
# ledger.sh check|update <arch>: holds abi/ to the library of that architecture in dist/ (tools/dist.sh), and to
# the ledger of the release before; or writes into it what is new, as of the version the package states.
set -euo pipefail
cd "$(dirname "$0")/.."
usage="usage: ledger.sh check|update <arch>"
what=${1:?$usage} arch=${2:?$usage}
library=dist/libokrt/lib/$arch/libokrt-1.okso
okld=$("${MCPP:-mcpp}" self env --target "$arch-openkal" --format json | jq -r .data.tools.okld)
case $what in
  check)
    since=()
    if release=$(git describe --tags --abbrev=0 2>/dev/null); then
      before=$(mktemp -d); trap 'rm -r "$before"' EXIT
      git archive "$release" abi | tar -x -C "$before"
      since=(--since "$before/abi")
    fi
    "$okld" abi check abi "$library" "${since[@]}"
    echo "abi/ states $library${release:+, and nothing that $release stated has changed}" ;;
  update) "$okld" abi update abi "$library" --version "$(sed -n 's/^version *= *"\(.*\)"/\1/p' mcpp.toml | head -1)" ;;
  *) echo "$usage" >&2; exit 2 ;;
esac

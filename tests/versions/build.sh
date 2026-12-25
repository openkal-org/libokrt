#!/usr/bin/env bash
# build.sh <arch>: images that meet the library in another release than their own, into out/<arch>/.
#
#   needs-later.oke          was linked with a release that has the node LIBOKRT_1.9: this one refuses it
#   later/libokrt.okso       such a release: this one, and what a release since 1.8 and one since 1.9 have added
#   later/libearlier.okso    a library that was linked with the one of 1.8
#   later/later.oke          a program that was linked with the one of 1.9 and uses that library
#
# No package has such a library, so the images are linked by hand: with the words a build of tests/program
# states in its contract, and the platform's own notes.
set -euo pipefail
arch=${1:?usage: tests/versions/build.sh <x86_64|aarch64>}
cd "$(dirname "$0")"
root=$PWD/../.. out=$PWD/../../out/$arch lib=$PWD/../../dist/libokrt-dev/lib/$arch-openkal
contract=$(ls -t ../program/target/"$arch"-openkal/*/mcpp-contract.json | head -1)
okld=$(cd ../program && "${MCPP:-mcpp}" self env --target "$arch-openkal" --format json | jq -r '.data.tools.okld')
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT

words() { jq -r "$1 | (.program, .args[])" "$contract"; }
mapfile -t cc  < <(words .compile.c)
mapfile -t cxx < <(words .compile.cxx)
mapfile -t ld  < <(words .link)

compile() {   # <source> [flag]...: the object's name on the standard output
  local source=$1 object; shift
  object=$work/$(basename "$source").o
  case $source in
    *.cpp) "${cxx[@]}" -std=c++23 "$@" -c "$source" -o "$object" ;;
    *)     "${cc[@]}" "$@" -c "$source" -o "$object" ;;
  esac
  echo "$object"
}
link() {      # <image> <word>...
  local image=$1; shift
  "${ld[@]}" "$@" "$work/ok-notes.S.o" -o "$image"
  "$okld" note "$image" > /dev/null
  "$okld" place "$image" > /dev/null
}

"$okld" note-source > "$work/ok-notes.S"
compile "$work/ok-notes.S" > /dev/null

# Two releases after this one: the objects its build linked, without the platform's notes, and what each adds. Their
# version scripts are written from their ledgers, as this one's is (build.mcpp).
mapfile -t objects < <(grep -v ok-notes "$(ls -t "$root"/target/"$arch"-openkal/*/objects/bin/libokrt.okso.list | head -1)")
release() {   # <directory> <source> <line of the ledger>...
  local at=$1 source=$2; shift 2
  mkdir -p "$at"
  { cat "$root/abi/names.txt"; printf '%s\n' "$@"; } > "$work/names.txt"
  "$okld" abi exports "$work/names.txt" --library LIBOKRT > "$work/exports.map"
  link "$at/libokrt.okso" -soname libokrt.okso --version-script="$work/exports.map" \
    --dynamic-list="$root/abi/replaceable.list" "${objects[@]}" "$(compile "$source")"
}
rm -rf "$out/later"
release "$work/earlier" earlier.c 'scale c 1.8.0'
release "$out/later"    later.c   'scale c 1.8.0 scale 1.9.0' 'scale c 1.9.0' 'later_name c 1.9.0'

link "$out/needs-later.oke" -e ok_main "$(compile needs-later.c)" "$lib/libokrt_image.a" "$out/later/libokrt.okso"
link "$out/later/libearlier.okso" -soname libearlier.okso "$(compile earlier.cpp -fvisibility=default)" "$lib/libokrt_image.a" "$work/earlier/libokrt.okso"
link "$out/later/later.oke" -e ok_main "$(compile later.cpp)" "$lib/libokrt_image.a" "$out/later/libearlier.okso" "$out/later/libokrt.okso"

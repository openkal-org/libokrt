#!/usr/bin/env bash
# build.sh <arch>: images that meet the library in another version than their own, into out/<arch>/.
#
#   needs-later.oke    was linked with a release that has the node LIBOKRT_1.9: this one refuses it
#   libokrt-2.okso     this library under another major version
#   second.oke         a program of that version
#   libsecond.okso     a library of that version, which `majors.oke', a program of this one, opens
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
  object=$work/$(basename "${source%.*}").o
  case $source in
    *.cpp) "${cxx[@]}" -std=c++23 "$@" -c "$source" -o "$object" ;;
    *)     "${cc[@]}" "$@" -c "$source" -o "$object" ;;
  esac
  echo "$object"
}
link() {      # <image> <word>...
  local image=$1; shift
  "${ld[@]}" "$@" "$work/ok-notes.o" -o "$image"
  "$okld" note "$image" > /dev/null
  "$okld" place "$image" > /dev/null
}

"$okld" note-source > "$work/ok-notes.S"
compile "$work/ok-notes.S" > /dev/null

# A later release, as far as its user sees it: its names and their nodes.
printf 'LIBOKRT_1.0 { global: okrt_main; local: *; };\nLIBOKRT_1.9 { global: later_name; } LIBOKRT_1.0;\n' > "$work/later.map"
mkdir "$work/later"
link "$work/later/libokrt-1.okso" -soname libokrt-1.okso --version-script="$work/later.map" "$(compile later.c)"
link "$out/needs-later.oke" -e ok_main "$(compile needs-later.c)" "$lib/libokrt_image.a" "$work/later/libokrt-1.okso"

# This release under the name of another major version: the objects its build linked, without the platform's notes.
mapfile -t objects < <(grep -v ok-notes "$(ls -t "$root"/target/"$arch"-openkal/*/objects/bin/libokrt-1.okso.list | head -1)")
{ echo 'LIBOKRT_2.0 { global:'; awk '!/^#/ && NF { print "  " $1 ";" }' "$root/abi/names.txt"; echo '  local: *; };'; } > "$work/second.map"
link "$out/libokrt-2.okso" -soname libokrt-2.okso --version-script="$work/second.map" --dynamic-list="$root/abi/replaceable.list" \
  "${objects[@]}"
second=("$(compile second.cpp)" "$lib/libokrt_image.a" "$out/libokrt-2.okso")
link "$out/libsecond.okso" -soname libsecond.okso "${second[@]}"
link "$out/second.oke" -e ok_main "$(compile second-program.cpp)" "${second[@]}"
link "$out/majors.oke" -e ok_main "$(compile majors.cpp)" "$lib/libokrt_image.a" "$lib/libokrt-1.okso"

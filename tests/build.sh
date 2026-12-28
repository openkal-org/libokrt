#!/usr/bin/env bash
# build.sh <arch>: the test images of an architecture over dist/ (docs/abi.md, "A release"), into out/<arch>/.
#
# Each image is a project of its own and names what it is linked with, the library among them: the packages are
# tested as what they are, before a platform names them. The order is that of the images' needs.
set -euo pipefail
arch=${1:?usage: tests/build.sh <x86_64|aarch64>}
cd "$(dirname "$0")"
out=$PWD/../out/$arch
mkdir -p "$out"
cp ../dist/libokrt/lib/"$arch"/libokrt.okso "$out/"

image() {   # <project> <file> [as <name>] [mcpp arguments]
  local project=$1 file=$2 as=$2
  shift 2
  if [ "${1:-}" = as ]; then as=$2; shift 2; fi
  ( cd "$project" && "${MCPP:-mcpp}" build --release --target "$arch-openkal" "$@" )
  local built
  built=$(ls -t "$project"/target/"$arch"-openkal/*/bin/"$file" | head -1)
  cp "$built" "$out/$as"
}

image store          libstore.okso
image other          libother.okso
image plugin         libplug.okso as libplug-2.okso --features second
image plugin         libplug.okso
image program        program.oke
image replace        replace.oke
image small/add      libadd.okso
image small/words    libwords.okso
image small/program  small.oke
image ends           ends.oke
image drives         drives.oke
image leaves         leaves.oke
image sqlite/half    libhalf.okso
image sqlite/program sqlite-program.oke
bash versions/build.sh "$arch"

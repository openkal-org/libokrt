#!/usr/bin/env bash
# dist.sh: the library for every architecture it has, and its two packages, each one for all of them, in dist/.
set -euo pipefail
cd "$(dirname "$0")/.."
packages=()
for arch in x86_64 aarch64 i686; do
  "${MCPP:-mcpp}" build --release --target "$arch-openkal"
  packages+=("$(ls -dt target/"$arch"-openkal/*/package | head -1)")
done
( cd tools && "${MCPP:-mcpp}" build --release )
"$(ls -t tools/target/*/*/bin/okrt-package | head -1)" merge dist "${packages[@]}"

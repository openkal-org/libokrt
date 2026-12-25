#!/usr/bin/env bash
# earlier.sh <okrun> <arch> <library>: the test images of every release before this one, with this library.
# GH_TOKEN reads the releases.
set -euo pipefail
okrun=$1 arch=$2 library=$3
here=$(cd "$(dirname "$0")" && pwd)
version=$(sed -n 's/^version *= *"\(.*\)"/\1/p' "$here/../mcpp.toml" | head -1)
work=$(mktemp -d)
failed=0 count=0
for tag in $(gh release list -R openkal-org/libokrt --limit 200 --json tagName --jq '.[].tagName'); do
  [ "$tag" != "$version" ] || continue
  gh release download "$tag" -R openkal-org/libokrt -p "libokrt-$tag-tests.tar.gz" -D "$work"
  mkdir "$work/$tag"
  tar -xzf "$work/libokrt-$tag-tests.tar.gz" -C "$work/$tag"
  images=$work/$tag/$arch
  cp "$library" "$images/"
  # What it lacked then, a release since may have; and the later release made for its test is not this one.
  rm -rf "$images/needs-later.oke" "$images/later"
  echo "== the images of $tag"
  bash "$here/run.sh" "$okrun" "$images" || failed=1
  count=$((count + 1))
done
echo "releases before $version: $count"
exit $failed

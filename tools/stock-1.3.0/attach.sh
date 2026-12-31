#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Add only the missing reviewed stock files to the existing public release.
set -euo pipefail
test "$GITHUB_REPOSITORY" = mdmarinato/MDMA
test "$GITHUB_REF" = refs/heads/dot/checkpoints
target=1a60352fe5e93a1977623982e2b1263796ff4a1c
tag=v1.3.0
release="repos/$GITHUB_REPOSITORY/releases/505176891"
manifest=downloads/v1.3.0/SHA256SUMS-STOCK.txt
root=tools/stock-1.3.0
work=$(mktemp -d "$RUNNER_TEMP/stock.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
test "$(git rev-parse "refs/tags/$tag^{commit}")" = "$target"
echo "e724a1fe49f7bc43528cea9fd15abfd366c845b8077f95e2dce9214e249d7932  $manifest" | sha256sum -c -
verify_release() {
  test "$(gh api "repos/$GITHUB_REPOSITORY/commits/$tag" --jq .sha)" = "$target"
  gh api "$release" > "$work/current.json"
  jq -e --arg target "$target" '
    .tag_name == "v1.3.0" and .target_commitish == $target and
    (.draft == false) and (.prerelease == false) and
    ([980029509,980029510,980029511,980029512,980029515,980029559] - [.assets[].id] | length == 0)
  ' "$work/current.json" > /dev/null
  while read -r digest name; do
    if [ "$name" = SHA256SUMS-STOCK.txt ]; then
      test "$digest" = "e724a1fe49f7bc43528cea9fd15abfd366c845b8077f95e2dce9214e249d7932"
    else
      grep -Fxq -- "$digest  $name" "$manifest"
    fi
  done < <(jq -r '.assets[] | [.digest[7:],.name] | @tsv' "$work/current.json")
}
verify_release
inputs="$work/inputs"
mkdir -p "$inputs"
checkout_source() {
  git init -q "$inputs/$1"
  git -C "$inputs/$1" fetch -q --no-tags --depth=1 "https://github.com/$2.git" "$3"
  test "$(git -C "$inputs/$1" rev-parse FETCH_HEAD)" = "$3"
}
checkout_source dinghy zvenson/dinghy ea1b6bf5973b11f9b4b806d08155602aaa0b505e
checkout_source router maxravedj/fm1-audio-router db71f370aa3b327e298b818855ba952dd3b9948f
checkout_source lwip lwip-tcpip/lwip 77dcd25a72509eb83f72b033d219b1d40cd8eb95
sdk=https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/raw/d179b4484759423312073f5fbb232501aa491047
while read -r hash path; do
  mkdir -p "$inputs/ac79/$(dirname "$path")"
  curl --proto '=https' -fsSL --max-time 60 --retry 2 "$sdk/$path" -o "$inputs/ac79/$path"
  echo "$hash  $inputs/ac79/$path" | sha256sum --strict -c -
done < <(jq -r '.inputs|to_entries[]|[.value.sha256,.key]|@tsv' "$root/ac79-inputs.json")

# Start with the same reviewed output and require a second identical build
# from the source kit before any upload. Neither path writes to a device.
cp downloads/v1.2.9/mdma-1.2.9.fwsc "$work/"
(cd "$work" && python3 "$GITHUB_WORKSPACE/tools/update-1.3.0/mdma-1.3.0.py" mdma-1.2.9.fwsc)
python3 "$root/package.py" "$inputs" "$work/new" "$work/mdma-1.3.0.fwsc"
cmp "$manifest" "$work/new/SHA256SUMS-STOCK.txt"
unzip -q "$work/new/MDMA-1.3.0-source.zip" -d "$work"
(
  cd "$work/MDMA-1.3.0-source"
  sha256sum --quiet --strict -c SHA256SUMS
  env -u GH_TOKEN python3 rebuild.py "$work/rebuilt.fwsc" >"$work/build.log" 2>&1 || {
    tail -n 30 "$work/build.log"
    exit 1
  }
)
cmp "$work/rebuilt.fwsc" "$work/new/mdma-1.3.0.fwsc"
verify_release
# Publish the notices and sources before making the binary available.
for file in Apache-2.0.txt MDMA-1.3.0-NOTICES.md MDMA-1.3.0-source.zip SHA256SUMS-STOCK.txt mdma-1.3.0.fwsc; do
  if ! jq -e --arg file "$file" 'any(.assets[]; .name==$file)' "$work/current.json" >/dev/null; then
    gh release upload "$tag" "$work/new/$file" --repo "$GITHUB_REPOSITORY"
  fi
  verify_release
done
gh release download "$tag" -p '*' --dir "$work/check" --repo "$GITHUB_REPOSITORY"
cmp "$manifest" "$work/check/SHA256SUMS-STOCK.txt"
(cd "$work/check" && sha256sum --strict -c SHA256SUMS-STOCK.txt)

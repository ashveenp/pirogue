#!/bin/bash
# Build the browser emulator and publish it to the gh-pages branch (GitHub Pages).
# The branch holds only the emulator, replaced each time. Run from anywhere.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[ -f "$HOME/.pirogue_env" ] && . "$HOME/.pirogue_env"

python3 "$ROOT/base/tools/build.py" "$ROOT/app" --web

REMOTE="$(git -C "$ROOT" remote get-url origin)"
SHA="$(git -C "$ROOT" rev-parse --short HEAD)"
OUT="$(mktemp -d)"
mkdir "$OUT/emu"
cp -r "$ROOT/app/build/emu/." "$OUT/emu/"
# The same build again at a web address that has never existed before (named by the commit), so no cache anywhere
# can hold an older copy of it: GitHub's CDN may keep /emu/ for up to ten minutes after a publish.
mkdir "$OUT/build-$SHA"
cp -r "$ROOT/app/build/emu/." "$OUT/build-$SHA/"
cp -r "$ROOT/base/web/fonts" "$OUT/fonts"      # the page loads ../fonts/fonts.css (Barlow, SIL OFL)
printf '<!doctype html><meta charset="utf-8"><meta http-equiv="refresh" content="0; url=emu/"><a href="emu/">PIROGUE emulator</a>\n' > "$OUT/index.html"
touch "$OUT/.nojekyll"
cd "$OUT"
git init -q -b gh-pages
git add -A
git -c user.name="Pirogue build" -c user.email="noreply@example.invalid" commit -q -m "Emulator from $SHA"
git push -q -f "$REMOTE" gh-pages
rm -rf "$OUT"

REPO="$(printf %s "$REMOTE" | sed -E 's#(git@github.com:|https://github.com/)##; s#\.git$##')"
echo "Published. After Pages is switched on: https://${REPO%%/*}.github.io/${REPO##*/}/emu/"
echo "A fresh address that cannot be cached: https://${REPO%%/*}.github.io/${REPO##*/}/build-$SHA/"

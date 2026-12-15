#!/usr/bin/env bash
# Builds the kernel and puts it, with the v86 emulator, into site/
# so it can be served as a static web page (used by the GitHub Pages workflow).
set -euo pipefail

make mykernel.bin

rm -rf site && mkdir -p site/bios
cp web/index.html mykernel.bin site/

# v86 emulator (BSD-2-Clause) from npm
tmp=$(mktemp -d)
(cd "$tmp" && npm pack v86 --silent >/dev/null && tar xzf v86-*.tgz)
cp "$tmp/package/build/libv86.js" "$tmp/package/build/v86.wasm" site/

# BIOS images (SeaBIOS, LGPL) from the v86 repository
git clone -q --depth 1 --filter=blob:none --sparse https://github.com/copy/v86.git "$tmp/v86"
(cd "$tmp/v86" && git sparse-checkout set bios >/dev/null)
cp "$tmp/v86/bios/seabios.bin" "$tmp/v86/bios/vgabios.bin" "$tmp/v86/bios/COPYING.LESSER" site/bios/

rm -rf "$tmp"
echo "Site ready in site/"

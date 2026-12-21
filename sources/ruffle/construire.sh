#!/bin/bash
# Construit NOTRE Ruffle web (selfhosted) depuis source/ (nightly-2026-11-22 + correctifs listés dans MODIFICATIONS.md).
# Outils : Rust stable (%USERPROFILE%\.cargo, cible wasm32 + rust-src), et dans outils/ : Node 24, binaryen version_129
# (wasm-opt), wasm-bindgen-cli 0.2.127 — les versions de la CI officielle de Ruffle.
# Le résultat est copié dans ../extraits/ruffle_web (ce que le launcher embarque).
set -e
ICI="$(cd "$(dirname "$0")" && pwd)"
export PATH="$USERPROFILE/.cargo/bin:$ICI/outils/node/node-v24.22.3-win-x64:$ICI/outils/binaryen/binaryen-version_129/bin:$ICI/outils/wasm-bindgen/wasm-bindgen-0.2.127-x86_64-pc-windows-msvc:$PATH"
export BUILD_WASM_MVP=true          # deux modules, comme la version officielle (avec et sans extensions WebAssembly)
export CFG_RELEASE_CHANNEL=nightly
cd "$ICI/source/web"
echo "== outils"; rustc --version; node --version; wasm-opt --version; wasm-bindgen --version
echo "== npm ci"; npm ci --no-audit --no-fund
echo "== ruffle-core (wasm)"; npm run build --workspace=ruffle-core
echo "== ruffle-selfhosted"; npm run build --workspace=ruffle-selfhosted
echo "== copie vers extraits/ruffle_web"
SORTIE="$ICI/../extraits/ruffle_web"
rm -rf "$SORTIE.nouveau"; mkdir -p "$SORTIE.nouveau"
cp -r packages/selfhosted/dist/. "$SORTIE.nouveau/"
cp "$ICI/source/LICENSE.md" "$SORTIE.nouveau/" 2>/dev/null || true
cp "$ICI/MODIFICATIONS.md" "$SORTIE.nouveau/"
ls -la "$SORTIE.nouveau"
echo "== fini"

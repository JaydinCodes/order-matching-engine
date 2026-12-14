#!/usr/bin/env bash
set -eo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"
version=4.0.7
sdk="$root/web/.emsdk"
if ! command -v em++ >/dev/null 2>&1; then
  if [ ! -d "$sdk/.git" ]; then
    git clone --depth 1 --branch "$version" https://github.com/emscripten-core/emsdk.git "$sdk"
  fi
  "$sdk/emsdk" install "$version"
  "$sdk/emsdk" activate "$version"
  source "$sdk/emsdk_env.sh"
fi
mkdir -p web/dist
cp web/public/index.html web/public/styles.css web/public/app.js web/dist/
em++ -std=c++20 -O2 -Wall -Wextra -I src web/bridge.cpp --no-entry \
  -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=web,node \
  -sALLOW_MEMORY_GROWTH=1 \
  '-sEXPORTED_FUNCTIONS=["_ome_submit","_ome_snapshot","_ome_reset"]' \
  '-sEXPORTED_RUNTIME_METHODS=["UTF8ToString"]' \
  -o web/dist/engine.mjs
node web/tests/wasm-smoke.mjs
printf '\nBuild ready: web/dist\n'

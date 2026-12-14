# MATCH / Engine Lab

A small responsive portfolio dashboard for the existing `ome::MatchingEngine` in `src/matching_engine.hpp`. The C++ implementation is compiled to WebAssembly, not reimplemented in JavaScript. No server, database, account, real exchange or API keys are required. The public instrument is synthetic. Every browser tab has an independent in-memory order book; a refresh starts a new sample session.

## Deploy on Vercel

1. Import `JaydinCodes/order-matching-engine` with Root Directory set to the repository root (not `web`) and framework preset Other.
2. The root `vercel.json` sets install command to empty, build command to `bash web/build.sh`, and output directory to `web/dist`. The script installs a pinned Emscripten SDK (4.0.7) if `em++` is not already available, compiles the actual C++ engine, copies the UI assets, and executes the WebAssembly smoke tests. Vercel's build environment must permit SDK downloads from GitHub and the Emscripten release storage.
3. Deploy. No runtime environment variables are needed. Confirm the green `C++ engine ready` status and place a crossing order before sharing the URL.

## Local development (Linux, WSL, macOS)

With Git, Python 3, Node.js, and Bash available, run from the repository root:

```sh
bash web/build.sh
python3 -m http.server 8080 --directory web/dist
```

Open `http://localhost:8080`. The first SDK install can be large; subsequent local runs reuse `web/.emsdk`. If an Emscripten SDK is already activated, the script uses it. On Windows use WSL or a Linux terminal. You can also compile using Docker with the pinned `emscripten/emsdk:4.0.7` image from the repository root (Linux/WSL syntax):

```sh
docker run --rm -v "$PWD:/src" -w /src emscripten/emsdk:4.0.7 bash web/build.sh
```

If remote SDK installation is blocked, build locally, then deploy the generated directory as a separate static Vercel project using the Vercel CLI from `web/dist` (Other framework, no build command, output directory `.`). The repository's Vercel configuration is intended for deployment from the repository root. Do not commit `web/.emsdk/` or `web/dist/`.

## Try it

- A sample book and two sample fills are seeded through the C++ engine on page load. The demo contains an example of multiple orders at the same price level.
- Submit a buy at 100.25 for 5 units; it crosses the best ask at 100.25 and reduces the existing sell quantity by 5.
- Submit a sell at 99.75 for 20 units to cross the best bid and create FIFO fills.
- Set an explicit ID, then try reusing it: the C++ engine rejects the duplicate.
- Expand the order count for each price level to inspect its FIFO queue. Export executed trades as CSV.
- Reset clears the book and trades. Load sample starts a fresh seeded session.

## Architecture

`web/public/app.js` renders JSON snapshots and sends order requests to the Emscripten exports from `web/bridge.cpp`. The adapter calls the existing MVP engine; the pool benchmark is not used by this UI. Matching rules, FIFO, trade IDs and partial fills are handled in C++. The adapter accepts integer cents, converts to the current engine's double price type, and returns integer cents to the UI. It bounds each session to 1,000 accepted orders, quantities to 1,000,000 units and explicit order IDs to 1,000,000,000. These are demo safeguards, not production exchange controls. No market orders, cancellation or amendments are exposed because the MVP engine does not implement them. Existing native CLI and benchmarks remain unchanged.

## Tests

`make test` runs the repository's original native tests. `bash web/build.sh` builds and runs `web/tests/wasm-smoke.mjs`, validating the adapter in the actual WebAssembly runtime before publishing. The adapter smoke tests cover FIFO, partial fills, resting-order execution price, duplicate-ID rejection, invalid input and reset. The UI does not silently fall back to a fake JavaScript matching engine if WebAssembly fails to load.

# Order Matching Engine

A C++20 order matching engine project with two practical entry points:

- A clean portfolio MVP with a simple command-line interface.
- A deterministic benchmark/perf harness for throughput profiling.

The MVP engine keeps buy orders sorted by highest price first, sell orders sorted by lowest price first, and preserves FIFO priority for orders at the same price level.

## Features

- Add buy and sell limit orders
- Generate order IDs when one is not provided
- Reject invalid orders
- Match crossing orders immediately
- Support partial fills
- Keep unmatched remaining quantity in the order book
- Record completed trades with IDs, order IDs, execution price, quantity, and sequence number
- View the live order book and completed trades from the CLI
- Run deterministic benchmark workloads for profiling

## Requirements

- A C++20 compiler such as `g++`
- `make` for the provided build commands
- `perf` only for the optional profiling workflow

No third-party libraries are required.

## Build And Run The CLI

```sh
make app
./build/order_matching_engine
```

On Windows PowerShell, run the generated executable as:

```powershell
.\build\order_matching_engine.exe
```

If you do not have `make`, compile directly:

```sh
g++ -std=c++20 -O2 -Wall -Wextra -pedantic -Isrc main.cpp -o order_matching_engine
```

## Run Tests

```sh
make test
```

This runs:

- `tests/test_engine.cpp`: MVP matching, validation, FIFO, sorting, generated IDs, and trade recording.
- `tests/engine_deterministic_tests.cpp`: deterministic benchmark-engine scenarios.

Without `make`, run the MVP tests directly:

```sh
g++ -std=c++20 -O2 -Wall -Wextra -pedantic -Isrc tests/test_engine.cpp -o engine_tests
./engine_tests
```

## Example CLI Usage

```text
Order Matching Engine
1. Add buy order
2. Add sell order
3. View order book
4. View trades
5. Exit
Choose an option: 2

Order ID [auto]:
Order type [limit]:
Limit price: 100.50
Quantity: 5
Accepted order #1.
No trades generated.
Remaining quantity resting in book: 5
```

Add a crossing buy order:

```text
Choose an option: 1

Order ID [auto]:
Order type [limit]:
Limit price: 101.00
Quantity: 3
Accepted order #2.
Trades:
  #1 buy=2 sell=1 qty=3 price=100.50 seq=3
Order fully filled.
```

## Matching Rules

- Only limit orders are supported in the MVP CLI engine.
- A buy order matches when its price is greater than or equal to the best sell price.
- A sell order matches when its price is less than or equal to the best buy price.
- Buy price priority is highest price first.
- Sell price priority is lowest price first.
- Orders at the same price execute FIFO.
- The execution price is the resting order price.
- Partial fills are supported.
- Any unmatched remaining quantity rests in the book.

## Validation Rules

Orders are rejected when:

- Side is missing
- Price is not finite or is less than or equal to zero
- Quantity is zero or negative
- Order type is not `limit`
- The provided order ID is zero
- The provided order ID has already been used

## Benchmark Harness

Build and run the pool-based benchmark:

```sh
make bench
./bench_run --mode maintenance --ops 5000000 --seed 12345
./bench_run --mode match --ops 5000000 --seed 12345 --cross 90
```

`bench_run` supports two workload modes:

- `--mode maintenance`: mostly resting-book maintenance with configurable add/cancel/replace mix.
- `--mode match`: same operation mix, but add/replace prices are biased to cross the spread more often.

Key flags:

- `--ops <N>`: total operations, default `5000000`.
- `--seed <N>`: deterministic RNG seed, default `12345`.
- `--cross <0-100>`: crossing bias percentage in `match` mode, default `80`.
- `--add <0-100>`: add percentage, default `60`.
- `--cancel <0-100>`: cancel percentage, default `25`.
- `--replace <0-100>`: replace percentage, default `15`.

`--add + --cancel + --replace` must equal `100`.

## Profiling

The optional perf workflow builds an `exchange` binary and records with a Codespaces-friendly software event:

```sh
make exchange
make perf-check
make perf-quick
make perf
```

Overrides:

```sh
make perf PERF_MODE=maintenance PERF_OPS=1000000 PERF_SEED=42
make perf-quick PERF_MODE=match PERF_SEED=7
```

Generated artifacts:

- `perf.data`
- `perf_report.txt`
- `perf.script`

## Project Structure

```text
.
|-- main.cpp                         # CLI entry point
|-- src/
|   |-- domain.hpp                   # MVP domain models and parsing helpers
|   |-- order_book.hpp               # MVP order book state and snapshots
|   |-- matching_engine.hpp          # MVP matching, validation, IDs, trades
|   |-- engine.hpp                   # Compatibility include for MVP engine
|   |-- engine_pool.hpp              # Pool/intrusive benchmark engine
|   `-- engine_array.hpp             # Array-based benchmark reference engine
|-- tests/
|   |-- test_engine.cpp              # MVP correctness tests
|   `-- engine_deterministic_tests.cpp
|-- bench/
|   `-- bench.cpp                    # Benchmark driver
|-- scripts/
|   `-- perf_workflow.sh             # perf helper workflow
|-- .github/workflows/ci.yml
|-- Makefile
`-- README.md
```

## Architecture Notes

The MVP engine (`ome::MatchingEngine`) favors clarity and demo-readiness:

- Domain models are isolated in `src/domain.hpp`.
- Book state is isolated in `src/order_book.hpp`.
- Matching and validation live in `src/matching_engine.hpp`.
- The CLI in `main.cpp` uses the same engine API as the tests.

The benchmark engine (`OrderBookPool`) is optimized around predictable memory access and low allocator overhead:

- Fixed tick range (`900..1100`) mapped into contiguous bid/ask level arrays.
- Intrusive FIFO nodes per price level.
- Freelist-backed `NodePool`.
- Dense vector order-ID index for cancel/replace lookup.

## Known Constraints

- MVP CLI uses `double` prices for readability; a production system should use integer ticks.
- Benchmark engine uses bounded integer ticks from `900` to `1100`.
- Engines are single-threaded.
- Benchmark harness assumes dense sequential order IDs.

## Future Improvements

- Use integer ticks in the MVP engine
- Add cancel and amend flows to the CLI
- Add market orders if needed
- Persist sample sessions or export trades to CSV
- Keep CI coverage for both CLI correctness and benchmark determinism

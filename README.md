# Order Matching Engine

A small C++20 limit order matching engine with a simple command-line interface. The engine keeps buy orders sorted by highest price first, sell orders sorted by lowest price first, and preserves FIFO priority for orders at the same price level.

## Features

- Add buy and sell limit orders
- Generate order IDs when one is not provided
- Reject invalid orders
- Match crossing orders immediately
- Support partial fills
- Keep unmatched remaining quantity in the order book
- Record completed trades with IDs, order IDs, execution price, quantity, and sequence number
- View the live order book and completed trades from the CLI

## Requirements

- A C++20 compiler such as `g++`
- `make` for the provided build commands

No third-party dependencies are required.

## Build And Run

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

Without `make`:

```sh
g++ -std=c++20 -O2 -Wall -Wextra -pedantic -Isrc tests/test_engine.cpp -o engine_tests
./engine_tests
```

The test executable covers matching behavior, partial fills, FIFO priority, book sorting, validation, generated IDs, and trade recording.

## Run Benchmark

```sh
make bench
./build/bench_run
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

- Only limit orders are supported.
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

## Project Structure

```text
.
|-- main.cpp                 # CLI entry point
|-- src/
|   |-- domain.hpp           # Domain models and parsing helpers
|   |-- order_book.hpp       # Order book state and snapshots
|   |-- matching_engine.hpp  # Matching, validation, ID generation, trades
|   `-- engine.hpp           # Compatibility include
|-- tests/
|   `-- test_engine.cpp      # Lightweight test executable
|-- bench/
|   `-- bench.cpp            # Simple synthetic benchmark
|-- Makefile
`-- README.md
```

## Future Improvements

- Use integer ticks instead of floating-point prices
- Add cancel and amend order flows
- Add market orders if needed
- Persist sample sessions or export trades to CSV
- Add continuous integration for build and test commands

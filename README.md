# Stock Exchange Engine (SEE)

A C++ stock exchange simulation engine focused on order management, price-time priority, trade execution, and efficient order-book operations.

The project explores the core mechanics behind electronic trading systems, with an emphasis on data structures, algorithmic efficiency, and modular C++ design.

## Features

- **Multiple Tickers:** Independent order books for different stocks.
- **Order Types:** LIMIT and MARKET orders.
- **Time-in-Force:** GTC (Good Till Cancelled) and IOC (Immediate or Cancel).
- **Price-Time Priority:** Better prices execute first; orders at the same price follow FIFO.
- **Partial Execution:** Orders can execute across multiple resting orders and price levels.
- **Order Cancellation:** Cancel resting orders using unique order IDs.
- **Trade Records:** Track executed prices, quantities, and participating order IDs.
- **Market Data:** Best bid, best ask, bid-ask spread, and last traded price.
- **Deterministic Simulation:** Seeded random order generation for reproducible testing.

## Architecture

The engine uses a price-level order book for each ticker.

### Order Book Structure

| Component | Data Structure | Purpose |
|---|---|---|
| BUY side | `std::map` with descending prices | Highest bid first |
| SELL side | `std::map` with ascending prices | Lowest ask first |
| Price level | `std::list<Order>` | FIFO order priority |
| Order index | `std::unordered_map<OrderId, OrderLocation>` | Fast order lookup and cancellation |

### Matching Engine

The matching engine:

1. Checks whether incoming orders can execute against the opposite side.
2. Selects the best available price.
3. Applies FIFO priority within each price level.
4. Executes trades at the resting order's price.
5. Handles partial fills and removes completed orders.
6. Processes MARKET and IOC order behaviour.

### Order Cancellation

An order index maps each order ID to its location in the order book.

This avoids scanning every order during cancellation and allows direct removal through stored list iterators.

## Complexity

| Operation | Expected Complexity |
|---|---|
| Best bid / best ask | O(1) |
| Price-level lookup / insertion | O(log P) |
| FIFO insertion at a price level | O(1) |
| Order lookup by ID | O(1) average |
| Cancellation after lookup | O(1) |
| Matching | Depends on the number of orders consumed |

`P` represents the number of distinct price levels.

These are data-structure-based complexity expectations, not benchmark measurements.

## Build and Run Tests

Requires a C++ compiler supporting C++17 or later.

Using GCC:

```bash
g++ -std=c++17 src/exchange.cpp src/simulator.cpp tests/matching-order_test.cpp -o matching-order_test.exe
```

Run:

```bash
matching-order_test.exe
```

### Test Results

**33 tests passed, 0 failed.**

The test suite covers order validation, matching, partial fills, FIFO priority, cancellation, market orders, IOC behaviour, market data, ticker isolation, and order-book integrity.

## Tech Stack

- **Language:** C++
- **Standard:** C++17
- **Compiler:** GCC / MinGW
- **Core Concepts:** STL, maps, lists, hash maps, iterators, algorithms, and object-oriented design.

---

*Stock Exchange Engine is an educational systems-engineering project exploring the architecture and mechanics of electronic trading systems.*

# C++ Limit Order Book Simulator

A small educational matching engine demonstrating price-time priority, limit and market orders, partial fills, cancellation, and integer-tick price representation.

## Build and test

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Implemented

- Best bid / best ask tracking
- Price-time priority using ordered price levels and FIFO queues
- Crossing limit orders and market orders
- Partial fills and trade records
- Cancellation of resting orders
- Integer price ticks to avoid floating-point price comparisons

## Scope and limitations

This is a learning project, not an exchange-grade matching engine. It does not implement market-data feeds, concurrency, persistence, order amendments, time-in-force policies, self-trade prevention, auction matching, or latency benchmarking. The current cancellation path scans price levels and queues; a production implementation would add direct iterators/indexes for efficient cancellation and carefully benchmark data structures.

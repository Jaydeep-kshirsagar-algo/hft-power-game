# HFT Market-Making & Inventory Risk Simulator (C++17)

Discrete-tick market-making simulation modeling inventory skewing, adverse selection, and drawdown under stochastic order arrivals.

## Benchmark Run (250,000 Ticks, `-O3`)
- **Runtime:** ~28.02 ms
- **Total Fills:** 174,002
- **Max |Inventory|:** 40
- **Final PnL:** 4214.5736
- **Max Drawdown:** 1.2068

## Build & Run
```bash
g++ -std=c++17 -O3 -Wall -Wextra main.cpp -o power_game
./power_game
```
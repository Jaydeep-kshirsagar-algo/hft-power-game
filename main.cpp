#include "power_game.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>

int main() {
    GameConfig cfg;
    cfg.initial_mid = 100.0;
    cfg.tick_size = 0.01;
    cfg.base_spread = 0.04;
    cfg.inventory_skew = 0.0025;
    cfg.volatility = 0.025;
    cfg.arrival_rate = 0.35;
    cfg.adverse_selection = 0.006;
    cfg.max_inventory = 40;
    cfg.steps = 250000;
    cfg.seed = 2026;

    auto t0 = std::chrono::steady_clock::now();
    HftPowerGame game(cfg);
    auto history = game.run();
    auto t1 = std::chrono::steady_clock::now();

    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    const auto& st = game.stats();

    std::cout << std::fixed << std::setprecision(4);
    std::cout << "Steps           : " << cfg.steps << "\n";
    std::cout << "Runtime (ms)    : " << ms << "\n";
    std::cout << "Total Fills     : " << st.total_fills << "\n";
    std::cout << "Max |Inventory| : " << st.max_abs_inventory << "\n";
    std::cout << "Final PnL       : " << st.final_pnl << "\n";
    std::cout << "Max Drawdown    : " << st.max_drawdown << "\n";
    std::cout << "Sharpe Ratio    : " << st.sharpe_like << "\n";

    return 0;
}

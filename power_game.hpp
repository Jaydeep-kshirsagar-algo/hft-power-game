#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

struct TickResult {
    double mid_price = 0.0;
    double bid_quote = 0.0;
    double ask_quote = 0.0;
    int inventory = 0;
    double cash = 0.0;
    double unrealized_pnl = 0.0;
    double total_pnl = 0.0;
};

struct GameConfig {
    double initial_mid = 100.0;
    double tick_size = 0.01;
    double base_spread = 0.04;
    double inventory_skew = 0.002;
    double volatility = 0.025;
    double arrival_rate = 0.35;
    double adverse_selection = 0.005;
    int max_inventory = 50;
    int steps = 10000;
    uint64_t seed = 42;
};

struct SummaryStats {
    double final_pnl = 0.0;
    double max_drawdown = 0.0;
    double sharpe_like = 0.0;
    int max_abs_inventory = 0;
    int total_fills = 0;
};

class HftPowerGame {
public:
    explicit HftPowerGame(const GameConfig& cfg) : cfg_(cfg), rng_(cfg.seed) {}

    std::vector<TickResult> run() {
        std::vector<TickResult> history;
        history.reserve(cfg_.steps);

        std::normal_distribution<double> normal(0.0, 1.0);
        std::uniform_real_distribution<double> uniform(0.0, 1.0);

        double mid = cfg_.initial_mid;
        double cash = 0.0;
        int inv = 0;
        int fills = 0;
        int max_abs_inv = 0;

        double dt = 1.0 / 252.0 / 6.5 / 3600.0;
        double step_vol = cfg_.volatility * std::sqrt(dt) * mid;

        for (int t = 0; t < cfg_.steps; ++t) {
            double shock = normal(rng_) * step_vol;
            mid = std::max(cfg_.tick_size, mid + shock);

            double skew = -cfg_.inventory_skew * static_cast<double>(inv);
            double half_spread = std::max(cfg_.tick_size, cfg_.base_spread * 0.5);

            double raw_bid = mid - half_spread + skew;
            double raw_ask = mid + half_spread + skew;

            double bid = std::floor(raw_bid / cfg_.tick_size) * cfg_.tick_size;
            double ask = std::ceil(raw_ask / cfg_.tick_size) * cfg_.tick_size;
            if (bid >= ask) {
                ask = bid + cfg_.tick_size;
            }

            if (uniform(rng_) < cfg_.arrival_rate && inv > -cfg_.max_inventory) {
                double fill_px = ask;
                cash += fill_px;
                inv -= 1;
                fills += 1;
                mid += cfg_.adverse_selection * cfg_.tick_size;
            }

            if (uniform(rng_) < cfg_.arrival_rate && inv < cfg_.max_inventory) {
                double fill_px = bid;
                cash -= fill_px;
                inv += 1;
                fills += 1;
                mid -= cfg_.adverse_selection * cfg_.tick_size;
            }

            max_abs_inv = std::max(max_abs_inv, std::abs(inv));

            double unrl = static_cast<double>(inv) * mid;
            double total = cash + unrl;

            history.push_back(TickResult{
                mid, bid, ask, inv, cash, unrl, total
            });
        }

        stats_.final_pnl = history.empty() ? 0.0 : history.back().total_pnl;
        stats_.max_abs_inventory = max_abs_inv;
        stats_.total_fills = fills;
        compute_risk_metrics(history);

        return history;
    }

    const SummaryStats& stats() const { return stats_; }

private:
    void compute_risk_metrics(const std::vector<TickResult>& history) {
        if (history.size() < 2) {
            return;
        }

        double peak = history[0].total_pnl;
        double max_dd = 0.0;
        std::vector<double> step_pnls;
        step_pnls.reserve(history.size() - 1);

        for (size_t i = 0; i < history.size(); ++i) {
            double pnl = history[i].total_pnl;
            if (pnl > peak) {
                peak = pnl;
            }
            double dd = peak - pnl;
            if (dd > max_dd) {
                max_dd = dd;
            }
            if (i > 0) {
                step_pnls.push_back(pnl - history[i - 1].total_pnl);
            }
        }

        double mean = 0.0;
        for (double x : step_pnls) {
            mean += x;
        }
        mean /= static_cast<double>(step_pnls.size());

        double var = 0.0;
        for (double x : step_pnls) {
            double d = x - mean;
            var += d * d;
        }
        var /= static_cast<double>(step_pnls.size() - 1);
        double sd = std::sqrt(var);

        stats_.max_drawdown = max_dd;
        stats_.sharpe_like = (sd > 1e-12) ? (mean / sd) * std::sqrt(static_cast<double>(step_pnls.size())) : 0.0;
    }

    GameConfig cfg_;
    std::mt19937_64 rng_;
    SummaryStats stats_;
};

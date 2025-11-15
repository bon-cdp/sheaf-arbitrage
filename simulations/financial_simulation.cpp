#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <numeric>
#include "solver.h"

// Generates data where arbitrage profit margins are normally distributed.
std::vector<MarketOutcome> generate_financial_sim_data(
    int num_events, 
    int markets_per_event, 
    double arbitrage_chance) 
{
    std::vector<MarketOutcome> data;
    data.reserve(num_events * markets_per_event * 2);

    std::random_device rd;
    std::mt19937 gen(rd());
    
    // Distribution for the profit margin of an arbitrage opportunity
    // Mean 0.5% profit, standard deviation 1%
    std::normal_distribution<> arb_profit_dist(0.005, 0.01);
    
    std::uniform_real_distribution<> arb_chance_dist(0.0, 1.0);
    std::uniform_real_distribution<> price_split_dist(0.4, 0.6);

    for (int i = 0; i < num_events; ++i) {
        EventID event_id = 3000 + i;
        bool arb_created_for_event = false;

        for (int j = 0; j < markets_per_event; ++j) {
            MarketID market_id = 200 + j;
            double yes_price, no_price;

            if (!arb_created_for_event && arb_chance_dist(gen) < arbitrage_chance) {
                double profit_margin = std::abs(arb_profit_dist(gen)); // Ensure profit is positive
                double combined_cost = 1.0 - profit_margin;
                
                // Split the combined cost into two prices
                yes_price = combined_cost * price_split_dist(gen);
                no_price = combined_cost - yes_price;

                arb_created_for_event = true;
            } else {
                // Generate a normal, non-arbitrage pair (sums to > 1.0)
                yes_price = 0.51 + (arb_chance_dist(gen) * 0.05);
                no_price = 0.51 + (arb_chance_dist(gen) * 0.05);
            }
            
            data.push_back({event_id, market_id, yes_price, true});
            data.push_back({event_id, market_id, no_price, false});
        }
    }
    return data;
}

int main() {
    // --- Simulation Parameters ---
    const int num_events = 25000;
    const int markets_per_event = 10;
    const double arbitrage_chance = 0.02; // 2% chance per event
    const int total_outcomes = num_events * markets_per_event * 2;

    // --- Financial Parameters ---
    const double stake_per_trade = 1000.0; // The amount we stake on one side of a profitable trade
    const double trading_fee_percent = 0.1; // e.g., 0.1% fee per trade
    const double slippage_percent = 0.05; // Assume a fixed 0.05% slippage cost

    std::cout << "--- Financial Simulation ---\n";
    std::cout << "Simulating " << total_outcomes << " outcomes...\n\n";

    // 1. Generate Data
    auto market_data = generate_financial_sim_data(num_events, markets_per_event, arbitrage_chance);

    // 2. Find Raw Opportunities
    auto opportunities = find_opportunities(market_data);
    std::cout << "Solver found " << opportunities.size() << " raw arbitrage opportunities.\n";

    // 3. Process Trades with Financial Model
    int executed_trades = 0;
    double total_revenue = 0.0;

    const double fee_margin = (trading_fee_percent / 100.0) * 2.0; // Fee on both legs
    const double slippage_margin = slippage_percent / 100.0;

    for (const auto& opp : opportunities) {
        double initial_profit_margin = 1.0 - opp.combined_cost;
        
        // Subtract costs from the profit margin
        double final_profit_margin = initial_profit_margin - fee_margin - slippage_margin;

        if (final_profit_margin > 0) {
            executed_trades++;
            // Revenue is the net profit margin multiplied by the stake.
            // This assumes we are scaling our bet to a standard size.
            total_revenue += final_profit_margin * stake_per_trade;
        }
    }
    
    std::cout << "Processing complete with financial model...\n\n";

    // 4. Report Results
    std::cout << "--- Simulation Results ---\n";
    std::cout << "Initial opportunities found: " << opportunities.size() << "\n";
    std::cout << "Profitable trades executed (after fees & slippage): " << executed_trades << "\n";
    std::cout << "Total Projected Revenue per Cycle: $" << total_revenue << "\n";
    if (executed_trades > 0) {
        std::cout << "Average Revenue per Executed Trade: $" << total_revenue / executed_trades << "\n";
    }

    return 0;
}

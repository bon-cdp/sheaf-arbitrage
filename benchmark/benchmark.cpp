#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include "solver.h"

// A more advanced data generator that simulates market conditions.
std::vector<MarketOutcome> generate_realistic_data(
    int num_events, 
    int markets_per_event, 
    double arbitrage_chance) 
{
    std::vector<MarketOutcome> data;
    data.reserve(num_events * markets_per_event * 2);

    // Use C++'s <random> library for better random number generation
    std::random_device rd;
    std::mt19937 gen(rd());
    
    // Distribution for regular prices, clustered around 0.51 (no arbitrage)
    std::normal_distribution<> regular_price_dist(0.51, 0.02);
    
    // Distribution for the 'yes' leg of a rare arbitrage opportunity
    std::uniform_real_distribution<> arb_yes_price_dist(0.48, 0.495);
    
    // Distribution to decide if an arbitrage should be created
    std::uniform_real_distribution<> arb_chance_dist(0.0, 1.0);

    for (int i = 0; i < num_events; ++i) {
        EventID event_id = 2000 + i;
        bool arb_created_for_event = false;

        for (int j = 0; j < markets_per_event; ++j) {
            MarketID market_id = 100 + j;
            double yes_price, no_price;

            // Check if we should create a rare arbitrage opportunity
            if (!arb_created_for_event && arb_chance_dist(gen) < arbitrage_chance) {
                yes_price = arb_yes_price_dist(gen);
                no_price = regular_price_dist(gen); // The other leg is normal
                arb_created_for_event = true;
            } else {
                // Generate a normal, non-arbitrage pair
                yes_price = regular_price_dist(gen);
                no_price = regular_price_dist(gen);
            }
            
            data.push_back({event_id, market_id, yes_price, true});
            data.push_back({event_id, market_id, no_price, false});
        }
    }
    return data;
}

int main() {
    // --- Benchmark Parameters ---
    const int num_events = 10000;
    const int markets_per_event = 10;
    const double arbitrage_chance = 0.05; // 5% chance per event
    const int total_outcomes = num_events * markets_per_event * 2;

    std::cout << "--- Arbitrage Solver Benchmark ---\\n";
    std::cout << "Configuration:\n"
              << "  - Events: " << num_events << "\n"
              << "  - Markets/Event: " << markets_per_event << "\n"
              << "  - Total Outcomes: " << total_outcomes << "\n\n";

    // 1. Generate Data
    std::cout << "Generating realistic market data...\n";
    auto market_data = generate_realistic_data(num_events, markets_per_event, arbitrage_chance);

    // 2. Time the Solver
    std::cout << "Running solver...\n";
    auto start_time = std::chrono::high_resolution_clock::now();
    
    auto opportunities = find_opportunities(market_data);
    
    auto end_time = std::chrono::high_resolution_clock::now();

    // 3. Report Results
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    std::cout << "\n--- Benchmark Results ---\\n";
    std::cout << "Found " << opportunities.size() << " opportunities.\n";
    std::cout << "Execution time: " << duration.count() << " milliseconds.\n";

    return 0;
}

#include <iostream>
#include <vector>
#include "datatypes.h"
#include "solver.h"

// --- MOCK DATA GENERATOR ---

std::vector<MarketOutcome> generate_mock_data() {
    std::vector<MarketOutcome> data;

    // Event 101: Clear arbitrage opportunity
    data.push_back({101, 1, 0.48, true});  // Best 'yes'
    data.push_back({101, 1, 0.53, false});
    data.push_back({101, 2, 0.51, true});
    data.push_back({101, 2, 0.50, false}); // Best 'no'

    // Event 102: No arbitrage
    data.push_back({102, 3, 0.55, true});
    data.push_back({102, 4, 0.49, false});

    // Event 103: One-sided market (should be ignored)
    data.push_back({103, 5, 0.60, true});
    data.push_back({103, 6, 0.61, true});
    
    // Event 104: Exact breakeven (should be ignored)
    data.push_back({104, 7, 0.50, true});
    data.push_back({104, 8, 0.50, false});

    return data;
}

// --- MAIN FUNCTION ---

int main() {
    std::cout << "Starting Arbitrage Finder...\n";

    // 1. Generate Data
    auto market_data = generate_mock_data();
    std::cout << "Generated " << market_data.size() << " market outcomes.\n";

    // 2. Solve
    auto opportunities = find_opportunities(market_data);
    std::cout << "Search complete.\n\n";

    // 3. Print Results
    if (opportunities.empty()) {
        std::cout << "No arbitrage opportunities found.\n";
    } else {
        std::cout << "Found " << opportunities.size() << " arbitrage opportunity/ies:\n";
        for (const auto& opp : opportunities) {
            std::cout << opp << std::endl;
        }
    }

    return 0;
}

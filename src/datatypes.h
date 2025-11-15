#pragma once

#include <iostream>
#include <cstdint>

// Using fixed-width integers for IDs is efficient.
using EventID = uint64_t;
using MarketID = uint16_t;

struct MarketOutcome {
    EventID event_id;
    MarketID market_id;
    double price;
    bool is_yes;
};

struct ArbitrageOpportunity {
    EventID event_id;
    MarketOutcome yes_leg;
    MarketOutcome no_leg;
    double combined_cost;
    double profit_margin;
};

// Overload the << operator for easy printing of opportunities.
std::ostream& operator<<(std::ostream& os, const ArbitrageOpportunity& opp);

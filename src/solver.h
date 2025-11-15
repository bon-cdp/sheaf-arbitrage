#pragma once

#include <vector>
#include "datatypes.h"

// Declares the solver function, making it available to other parts of the program.
std::vector<ArbitrageOpportunity> find_opportunities(const std::vector<MarketOutcome>& outcomes);

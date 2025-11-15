#include <gtest/gtest.h>
#include "solver.h" // Include the header for the code we're testing

// Test fixture for the Solver tests
class SolverTest : public ::testing::Test {
protected:
    // You can define helper functions or member variables here
    // that can be used in all tests in this test suite.
};

// Test case to verify that a clear arbitrage opportunity is found.
TEST_F(SolverTest, FindsBasicArbitrage) {
    // 1. Arrange: Set up the test data
    std::vector<MarketOutcome> test_data;
    test_data.push_back({101, 1, 0.48, true});  // Best 'yes'
    test_data.push_back({101, 2, 0.50, false}); // Best 'no'
    test_data.push_back({101, 3, 0.51, true});
    test_data.push_back({101, 4, 0.52, false});

    // 2. Act: Run the function being tested
    auto opportunities = find_opportunities(test_data);

    // 3. Assert: Check if the results are correct
    ASSERT_EQ(opportunities.size(), 1); // We expect to find exactly one opportunity.

    const auto& opp = opportunities[0];
    EXPECT_EQ(opp.event_id, 101);
    EXPECT_EQ(opp.yes_leg.market_id, 1);
    EXPECT_EQ(opp.no_leg.market_id, 2);
    
    // For floating-point numbers, it's better to use EXPECT_DOUBLE_EQ or EXPECT_NEAR
    EXPECT_DOUBLE_EQ(opp.combined_cost, 0.98);
    EXPECT_DOUBLE_EQ(opp.profit_margin, 1.0 - 0.98);
}

// Test case to verify that no opportunity is found when none exists.
TEST_F(SolverTest, HandlesNoArbitrage) {
    // 1. Arrange
    std::vector<MarketOutcome> test_data;
    test_data.push_back({102, 3, 0.55, true});
    test_data.push_back({102, 4, 0.49, false});

    // 2. Act
    auto opportunities = find_opportunities(test_data);

    // 3. Assert
    ASSERT_EQ(opportunities.size(), 0); // We expect zero opportunities.
}

#include "solver.h"
#include "ThreadPool.h"
#include <unordered_map>
#include <limits>
#include <vector>
#include <future>
#include <thread>
#include <algorithm>
#include <iterator>
#include <immintrin.h> // For SIMD intrinsics (AVX2)

// Implementation of the ostream operator remains the same...
std::ostream& operator<<(std::ostream& os, const ArbitrageOpportunity& opp) {
    os << "----------------------------------------\n"
       << "Arbitrage Found for Event ID: " << opp.event_id << "\n"
       << "  -> Buy 'YES' leg from Market " << opp.yes_leg.market_id 
       << " @ " << opp.yes_leg.price << "\n"
       << "  -> Buy 'NO'  leg from Market " << opp.no_leg.market_id 
       << " @ " << opp.no_leg.price << "\n"
       << "  Combined Cost: " << opp.combined_cost << "\n"
       << "  Profit Margin: " << opp.profit_margin * 100.0 << "%\n"
       << "----------------------------------------";
    return os;
}

// SIMD helper to find the index of the minimum price in a vector of outcomes
int find_min_price_idx_simd(const std::vector<const MarketOutcome*>& outcomes) {
    if (outcomes.empty()) return -1;

    __m256d min_prices_vec = _mm256_set1_pd(std::numeric_limits<double>::max());
    double min_price = std::numeric_limits<double>::max();
    int min_idx = -1;

    size_t i = 0;
    // Process 4 doubles at a time
    for (; i + 3 < outcomes.size(); i += 4) {
        __m256d prices = _mm256_set_pd(outcomes[i+3]->price, outcomes[i+2]->price, outcomes[i+1]->price, outcomes[i]->price);
        min_prices_vec = _mm256_min_pd(min_prices_vec, prices);
    }

    // Horizontal reduction to find the minimum from the SIMD vector
    double temp[4];
    _mm256_storeu_pd(temp, min_prices_vec);
    min_price = std::min({temp[0], temp[1], temp[2], temp[3]});

    // Process remaining elements
    for (; i < outcomes.size(); ++i) {
        if (outcomes[i]->price < min_price) {
            min_price = outcomes[i]->price;
        }
    }
    
    // Find the index of the minimum value (SIMD helps narrow down the search)
    for(size_t j = 0; j < outcomes.size(); ++j) {
        if(outcomes[j]->price == min_price) {
            min_idx = j;
            break;
        }
    }

    return min_idx;
}


// This function processes a BATCH of events. This is what we submit to the thread pool.
std::vector<ArbitrageOpportunity> process_event_batch(
    const std::vector<std::pair<EventID, std::vector<MarketOutcome>>>& batch)
{
    std::vector<ArbitrageOpportunity> batch_opportunities;

    for (const auto& [event_id, event_outcomes] : batch) {
        std::vector<const MarketOutcome*> yes_outcomes;
        std::vector<const MarketOutcome*> no_outcomes;
        yes_outcomes.reserve(event_outcomes.size() / 2);
        no_outcomes.reserve(event_outcomes.size() / 2);

        for(const auto& outcome : event_outcomes) {
            if (outcome.is_yes) {
                yes_outcomes.push_back(&outcome);
            } else {
                no_outcomes.push_back(&outcome);
            }
        }

        int min_yes_idx = find_min_price_idx_simd(yes_outcomes);
        int min_no_idx = find_min_price_idx_simd(no_outcomes);

        if (min_yes_idx != -1 && min_no_idx != -1) {
            const MarketOutcome& min_yes_leg = *yes_outcomes[min_yes_idx];
            const MarketOutcome& min_no_leg = *no_outcomes[min_no_idx];
            double combined_cost = min_yes_leg.price + min_no_leg.price;

            if (combined_cost < 1.0) {
                batch_opportunities.push_back({
                    event_id,
                    min_yes_leg,
                    min_no_leg,
                    combined_cost,
                    1.0 - combined_cost
                });
            }
        }
    }
    return batch_opportunities;
}

std::vector<ArbitrageOpportunity> find_opportunities(const std::vector<MarketOutcome>& outcomes) {
    // 1. Partition remains the same
    std::unordered_map<EventID, std::vector<MarketOutcome>> partitioned_events;
    for (const auto& outcome : outcomes) {
        partitioned_events[outcome.event_id].push_back(outcome);
    }

    if (partitioned_events.empty()) {
        return {};
    }

    // 2. Create Thread Pool and Batches
    unsigned int num_threads = std::thread::hardware_concurrency();
    ThreadPool pool(num_threads);
    std::vector<std::future<std::vector<ArbitrageOpportunity>>> futures;

    // Convert map to vector for easier batching
    std::vector<std::pair<EventID, std::vector<MarketOutcome>>> event_vec;
    event_vec.reserve(partitioned_events.size());
    for(auto& pair : partitioned_events) {
        event_vec.push_back(std::move(pair));
    }

    size_t batch_size = (event_vec.size() + num_threads - 1) / num_threads; // Ceiling division
    
    for (size_t i = 0; i < event_vec.size(); i += batch_size) {
        std::vector<std::pair<EventID, std::vector<MarketOutcome>>> batch;
        auto last = std::min(i + batch_size, event_vec.size());
        batch.reserve(last - i);
        for(size_t j = i; j < last; ++j) {
            batch.push_back(std::move(event_vec[j]));
        }
        
        futures.emplace_back(pool.enqueue(process_event_batch, std::move(batch)));
    }

    // 3. Collect results
    std::vector<ArbitrageOpportunity> all_opportunities;
    for (auto& f : futures) {
        std::vector<ArbitrageOpportunity> batch_opportunities = f.get();
        all_opportunities.insert(all_opportunities.end(),
                                 std::make_move_iterator(batch_opportunities.begin()),
                                 std::make_move_iterator(batch_opportunities.end()));
    }

    return all_opportunities;
}


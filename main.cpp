#include <iostream>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <random>
#include <chrono>

#include "order.hpp"
#include "pricelevel.hpp"
#include "order_book_v1.hpp"
#include "order_book_v2.hpp"

int main() {
    const int TEST_ORDERS = 500000; 
    const int32_t ALLOCATION_MIN = 975;
    const int32_t ALLOCATION_MAX = 1025;

    std::cout << "=== ZERO-POINTER-CHASING HFT BENCHMARK ===" << std::endl;

    // Seed data generator identically for both pipelines
    std::mt19937 rng(1337);
    std::uniform_int_distribution<int32_t> price_dist(975, 1025);
    std::uniform_int_distribution<uint32_t> qty_dist(5, 50);
    std::uniform_int_distribution<int> side_dist(0, 1);

    std::vector<OrderV1*> v1_stream;
    std::vector<Order> v2_pool;
    v1_stream.reserve(TEST_ORDERS);
    v2_pool.reserve(TEST_ORDERS);

    for (int i = 0; i < TEST_ORDERS; ++i) {
        bool side = (side_dist(rng) == 1);
        int32_t price = price_dist(rng);
        uint32_t qty = qty_dist(rng);

        v1_stream.push_back(new OrderV1(i + 1, side, price, qty));
        v2_pool.emplace_back(i + 1, side, price, qty);
    }

    std::cout << "Data matrices stabilized. Commencing execution engines...\n" << std::endl;
    std::ios_base::sync_with_stdio(false);

    // Phase 1: Map-Based Execution
    OrderBookV1 book_v1;
    auto start_v1 = std::chrono::high_resolution_clock::now();
    for (auto* ord : v1_stream) {
        book_v1.cross(ord);
    }
    auto end_v1 = std::chrono::high_resolution_clock::now();
    auto dur_v1 = std::chrono::duration_cast<std::chrono::microseconds>(end_v1 - start_v1).count();

    // Phase 2: Bitmap Array Execution
    OrderBookV2 book_v2(ALLOCATION_MIN, ALLOCATION_MAX);
    auto start_v2 = std::chrono::high_resolution_clock::now();
    for (int32_t i = 0; i < TEST_ORDERS; ++i) {
        book_v2.cross(i, v2_pool);
    }
    auto end_v2 = std::chrono::high_resolution_clock::now();
    auto dur_v2 = std::chrono::duration_cast<std::chrono::microseconds>(end_v2 - start_v2).count();

    std::cout << "-------------------------------------------------" << std::endl;
    std::cout << "Phase 1 (Map) Total Time      : " << dur_v1 << " us" << std::endl;
    std::cout << "Phase 2 (Bitmap) Total Time   : " << dur_v2 << " us" << std::endl;
    std::cout << "-------------------------------------------------" << std::endl;

    double speedup = static_cast<double>(dur_v1) / (dur_v2 ? dur_v2 : 1);
    std::cout << "Performance Scaling Factor    : " << speedup << "x faster." << std::endl;
    std::cout << "=================================================" << std::endl;

    for (auto* o : v1_stream) delete o;
    return 0;
}
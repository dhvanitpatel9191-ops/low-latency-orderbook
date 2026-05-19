#pragma once
#include "order.hpp"
#include <vector>
#include <cstdint>

struct PriceLevel {

    int32_t price;
    int32_t head_idx; // Stores index inside the global order pool
    int32_t tail_idx;

    PriceLevel(int32_t p = 0) : price(p), head_idx(-1), tail_idx(-1) {}

    // Inline queue mechanics directly inside the cache line
    inline void add_order(int32_t order_idx, std::vector<Order>& pool) {

        if (head_idx == -1) {

            head_idx = order_idx;
            tail_idx = order_idx;
            pool[order_idx].next_idx = -1;
            pool[order_idx].prev_idx = -1;

        }

        else {

            pool[tail_idx].next_idx = order_idx;
            pool[order_idx].prev_idx = tail_idx;
            pool[order_idx].next_idx = -1;
            tail_idx = order_idx;
        
        }

    }

    inline void remove_order(int32_t order_idx, std::vector<Order>& pool) {

        int32_t p_idx = pool[order_idx].prev_idx;
        int32_t n_idx = pool[order_idx].next_idx;

        if (order_idx == head_idx) head_idx = n_idx;
        if (order_idx == tail_idx) tail_idx = p_idx;

        if (p_idx != -1) pool[p_idx].next_idx = n_idx;
        if (n_idx != -1) pool[n_idx].prev_idx = p_idx;

        pool[order_idx].next_idx = -1;
        pool[order_idx].prev_idx = -1;

    }
};
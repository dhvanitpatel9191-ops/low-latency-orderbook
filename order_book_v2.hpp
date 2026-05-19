#pragma once
#include "order.hpp"
#include "pricelevel.hpp"
#include <vector>
#include <algorithm>
#include <cstdint>

class OrderBookV2 {
private:
    int32_t base_price;
    int32_t max_range;
    std::vector<PriceLevel> bid_levels;
    std::vector<PriceLevel> ask_levels;
    
    uint64_t bid_bits;
    uint64_t ask_bits;

    inline void set_bit(uint64_t& bitmap, int32_t idx) { bitmap |= (1ULL << idx); }
    inline void clear_bit(uint64_t& bitmap, int32_t idx) { bitmap &= ~(1ULL << idx); }

    inline int32_t scan_highest_bid() const {
        return bid_bits == 0 ? -1 : 63 - __builtin_clzll(bid_bits);
    }

    inline int32_t scan_lowest_ask() const {
        return ask_bits == 0 ? -1 : __builtin_ctzll(ask_bits);
    }

public:
    int32_t highest_bid;
    int32_t lowest_ask;

    OrderBookV2(int32_t min_price, int32_t max_price) 
        : base_price(min_price), max_range(64), bid_bits(0), ask_bits(0),
          highest_bid(min_price - 1), lowest_ask(max_price + 1) 
    {
        bid_levels.assign(max_range, PriceLevel(0));
        ask_levels.assign(max_range, PriceLevel(0));
        for (int32_t i = 0; i < max_range; ++i) {
            bid_levels[i].price = base_price + i;
            ask_levels[i].price = base_price + i;
        }
    }

    // Pass the flat memory pool by reference along with the index of the incoming order
    void cross(int32_t inorder_idx, std::vector<Order>& pool) {
        Order& inorder = pool[inorder_idx];

        if (inorder.side) { // INCOMING BUY
            while (inorder.left_qty > 0 && lowest_ask <= (base_price + max_range - 1) && inorder.price >= lowest_ask) {
                int32_t ask_idx = lowest_ask - base_price;
                PriceLevel& match = ask_levels[ask_idx];

                while (match.head_idx != -1 && inorder.left_qty > 0) {
                    Order& resting_order = pool[match.head_idx];
                    uint32_t matchqty = std::min(inorder.left_qty, resting_order.left_qty);
                    
                    inorder.left_qty -= matchqty;
                    resting_order.left_qty -= matchqty;

                    if (resting_order.left_qty == 0) {
                        match.remove_order(match.head_idx, pool);
                    }
                }

                if (match.head_idx == -1) {
                    clear_bit(ask_bits, ask_idx);
                    int32_t next_ask_idx = scan_lowest_ask();
                    if (next_ask_idx != -1) {
                        lowest_ask = base_price + next_ask_idx;
                    } 
                    else {
                        lowest_ask = base_price + max_range; 
                        break; 
                    }
                } 
                else {
                    break; 
                }
            }
            if (inorder.left_qty > 0) {
                int32_t idx = inorder.price - base_price;
                if (idx >= 0 && idx < max_range) {
                    bid_levels[idx].add_order(inorder_idx, pool);
                    set_bit(bid_bits, idx);
                    if (inorder.price > highest_bid) highest_bid = inorder.price;
                }
            }
        } 
        else { // INCOMING SELL
            while (inorder.left_qty > 0 && highest_bid >= base_price && inorder.price <= highest_bid) {
                int32_t bid_idx = highest_bid - base_price;
                PriceLevel& match = bid_levels[bid_idx];

                while (match.head_idx != -1 && inorder.left_qty > 0) {
                    Order& resting_order = pool[match.head_idx];
                    uint32_t matchqty = std::min(inorder.left_qty, resting_order.left_qty);
                    
                    inorder.left_qty -= matchqty;
                    resting_order.left_qty -= matchqty;

                    if (resting_order.left_qty == 0) {
                        match.remove_order(match.head_idx, pool);
                    }
                }

                if (match.head_idx == -1) {
                    clear_bit(bid_bits, bid_idx);
                    int32_t next_bid_idx = scan_highest_bid();
                    if (next_bid_idx != -1) {
                        highest_bid = base_price + next_bid_idx;
                    } else {
                        highest_bid = base_price - 1;
                        break; 
                    }
                } else {
                    break;
                }
            }
            if (inorder.left_qty > 0) {
                int32_t idx = inorder.price - base_price;
                if (idx >= 0 && idx < max_range) {
                    ask_levels[idx].add_order(inorder_idx, pool);
                    set_bit(ask_bits, idx);
                    if (inorder.price < lowest_ask) lowest_ask = inorder.price;
                }
            }
        }
    }
};
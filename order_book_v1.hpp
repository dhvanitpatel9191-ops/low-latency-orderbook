#pragma once
#include "order.hpp"
#include <unordered_map>
#include <algorithm>
#include <cstdint>

struct PriceLevelV1 {
    int32_t price;
    OrderV1* head;
    OrderV1* tail;

    PriceLevelV1(int32_t p) : price(p), head(nullptr), tail(nullptr) {}

    void add_order(OrderV1* ord) {
        if (!head) {
            head = ord;
            tail = ord;
        } else {
            tail->next = ord;
            ord->prev = tail;
            tail = ord;
        }
    }

};

class OrderBookV1 {
private:

    std::unordered_map<int32_t, PriceLevelV1*> ask_levels;
    std::unordered_map<int32_t, PriceLevelV1*> bid_levels;

public:

    int32_t highest_bid;
    int32_t lowest_ask;

    OrderBookV1() : highest_bid(0x80000000), lowest_ask(0x7fffffff) {}

    ~OrderBookV1() {
        for (auto& pair : ask_levels) delete pair.second;
        for (auto& pair : bid_levels) delete pair.second;
    }

    void cross(OrderV1* inorder) {
        if (inorder->side) { 

            while (inorder->left_qty > 0 && !ask_levels.empty() && inorder->price >= lowest_ask) {
                auto it = ask_levels.find(lowest_ask);
                if (it == ask_levels.end()) break;

                PriceLevelV1* match = it->second;

                while (match->head != nullptr && inorder->left_qty > 0) {
                    OrderV1* resting = match->head;
                    uint32_t matchqty = std::min(inorder->left_qty, resting->left_qty);

                    inorder->left_qty -= matchqty;
                    resting->left_qty -= matchqty;

                    if (resting->left_qty == 0) {
                        match->head = resting->next;
                    } 
                    else {
                        break;
                    }
                }

                if (match->head == nullptr) {
                    delete match;
                    ask_levels.erase(it);

                    if (ask_levels.empty()) {
                        lowest_ask = 0x7fffffff;
                    } 
                    else {
                        int32_t new_lowest = 0x7fffffff;
                        for (const auto& pair : ask_levels) {
                            if (pair.first < new_lowest) new_lowest = pair.first;
                        }
                        lowest_ask = new_lowest;
                    }
                }

                else {
                    break;
                }

            }
            if (inorder->left_qty > 0) {

                auto it = bid_levels.find(inorder->price);

                if (it == bid_levels.end()) {
                    bid_levels[inorder->price] = new PriceLevelV1(inorder->price);
                }

                bid_levels[inorder->price]->add_order(inorder);
                if (inorder->price > highest_bid) highest_bid = inorder->price;

            }
        } 

        else { 

            while (inorder->left_qty > 0 && !bid_levels.empty() && inorder->price <= highest_bid) {
                auto it = bid_levels.find(highest_bid);
                if (it == bid_levels.end()) break;

                PriceLevelV1* match = it->second;

                while (match->head != nullptr && inorder->left_qty > 0) {

                    OrderV1* resting = match->head;
                    uint32_t matchqty = std::min(inorder->left_qty, resting->left_qty);

                    inorder->left_qty -= matchqty;
                    resting->left_qty -= matchqty;

                    if(resting->left_qty == 0){
                        match->head = resting->next;
                    } 
                    else{
                        break;
                    }

                }

                if (match->head == nullptr) {
                    delete match;
                    bid_levels.erase(it);

                    if (bid_levels.empty()) {
                        highest_bid = 0x80000000;
                    }
                    else {
                        int32_t new_highest = 0x80000000;
                        for (const auto& pair : bid_levels) {
                            if (pair.first > new_highest) new_highest = pair.first;
                        }
                        highest_bid = new_highest;
                    }
                } 
                else {
                    break;
                }

            }

            if (inorder->left_qty > 0){
                auto it = ask_levels.find(inorder->price);
                if (it == ask_levels.end()) {
                    ask_levels[inorder->price] = new PriceLevelV1(inorder->price);
                }
                ask_levels[inorder->price]->add_order(inorder);
                if (inorder->price < lowest_ask) lowest_ask = inorder->price;
            }

        }
    }
};
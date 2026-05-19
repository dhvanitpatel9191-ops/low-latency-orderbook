#pragma once
#include <cstdint>

// --- Used for Phase 1 (Traditional Map + Pointer Engine) ---
struct OrderV1 {
    uint32_t order_id;
    bool side;
    int32_t price;
    uint32_t left_qty;
    OrderV1* next;
    OrderV1* prev;

    OrderV1(uint32_t id, bool s, int32_t p, uint32_t qty)
        : order_id(id), side(s), price(p), left_qty(qty), next(nullptr), prev(nullptr) {}
};

// --- Used for Phase 2 (Contiguous Array + Bitmap Engine) ---
struct Order {
    uint32_t order_id;
    bool side;
    int32_t price;
    uint32_t left_qty;
    int32_t next_idx; 
    int32_t prev_idx;

    Order() : order_id(0), side(false), price(0), left_qty(0), next_idx(-1), prev_idx(-1) {}
    Order(uint32_t id, bool s, int32_t p, uint32_t qty)
        : order_id(id), side(s), price(p), left_qty(qty), next_idx(-1), prev_idx(-1) {}
};
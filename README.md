# hft-low-latency-orderbook

An ultra-low latency Central Limit Order Book (CLOB) matching engine core implemented in pure, bare-metal C++20. This engine is optimized to maximize hardware L1/L2 cache spatial locality, enforce strict execution determinism, and achieve single-clock-cycle bitwise price scanning.

## 🚀 Performance Benchmarks
* **Phase 1 (Baseline Map-Driven Engine):** ~23,145 μs
* **Phase 2 (Contiguous Bitmap Array Core):** ~4,574 μs
* **Absolute Speedup Factor:** **5.06x Performance Increase**

*Benchmark metrics were collected over a deterministic simulation stream of 500,000 pseudo-random order injections (Bids and Asks) across a localized price coordinate window.*

---

## 🛠️ Architectural Optimization Matrix

This engine explicitly demonstrates **mechanical sympathy** by shifting away from heavy high-level object-oriented abstractions to align memory execution directly with physical CPU structures and modern execution pipelines.

### 1. Eliminating OS Heap Allocations
* **The Phase 1 Trap:** Instantiating individual `Order` objects dynamically via `new` or smart pointers forces constant requests to the operating system heap. This invokes high-overhead kernel context switches and heavily fragments system memory.
* **The Phase 2 Fix:** Implements a pre-allocated, flat global pool (`std::vector<Order> pool`). Incoming order instances are registered sequentially inside a fixed block of contiguous memory. No memory allocations or deallocations occur during the critical path of matching loop execution.

### 2. Zero-Pointer Intrusive Index Chains
* **The Phase 1 Trap:** Storing absolute 64-bit virtual memory addresses (`OrderV1*`) forces the CPU to jump across unpredictable memory fragments to traverse priority queues, leading to catastrophic L1 data cache misses.
* **The Phase 2 Fix:** Price levels track order queues using relative 32-bit integer indices (`int32_t next_idx`) bound directly to the global pool slots. This compresses the metadata memory footprint by **50%**, allowing twice as many links to pack into a single 64-byte L1 cache line, keeping the execution trail hot.

### 3. Direct-Offset Coordinate Mapping
* **The Phase 1 Trap:** Organizing active buy and sell queues inside dynamic associative structures like `std::unordered_map` risks non-deterministic execution spikes due to unexpected hash collisions, rehashing cycles, and bucket chaining.
* **The Phase 2 Fix:** Active prices are mapped directly into flat, sequential vectors using direct mathematical price offsets. Priority row discovery resolves instantly via raw $O(1)$ pointer arithmetic.

### 4. Hardware-Accelerated Bitwise Price Scanning
* Rather than maintaining complex tree paths or running sorting algorithms to discover the inside market (highest bid / lowest ask), active price layers are tracked inside highly dense 64-bit unsigned integer bitmaps (`bid_bits` and `ask_bits`).
* Finding execution boundaries translates directly into single-clock-cycle machine instructions utilizing compiler intrinsics:
  * **Highest Bid Scanning:** Calculated instantly via `__builtin_clzll` (Count Leading Zeros).
  * **Lowest Ask Scanning:** Calculated instantly via `__builtin_ctzll` (Count Trailing Zeros).

---

## 📁 Repository Structure

```text
hft-low-latency-orderbook/
├── order.hpp          # Structural layout configurations for OrderV1 and optimized Order
├── pricelevel.hpp     # Intrusive index-based priority chain tracking mechanics
├── order_book_v1.hpp  # Baseline map-driven, pointer-chasing validation framework
├── order_book_v2.hpp  # High-performance hardware-bitmask flat-array matching core
├── main.cpp           # Unified deterministic telemetry benchmark simulation harness
└── .gitignore         # Strict compiler asset and local environment exclusion boundary
```
⚙️ Compilation & Deployment Instructions
To compile and execute the benchmark harness on your machine, deploy the compilation stream using a modern compiler supporting standard C++20 along with full compiler vectorization optimizations:

Bash
# Compile using native architecture and maximum optimization vectors
g++ -O3 -std=c++20 -march=native main.cpp -o hft_engine_benchmark

# Run the telemetry benchmark
./hft_engine_benchmark


=== ZERO-POINTER-CHASING HFT BENCHMARK ===
[SYSTEM] Instantiating 500k Order Stream...
[SYSTEM] Commencing execution engines...

-------------------------------------------------
Phase 1 (Map) Total Time      : 23145 us
Phase 2 (Bitmap) Total Time   : 4574 us
-------------------------------------------------
[METRIC] Absolute Acceleration Factor: 5.06x
[STATUS] Verification: Engines Match Structurally.


```

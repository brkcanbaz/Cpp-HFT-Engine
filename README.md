# 🚀 Ultra-Low Latency HFT Matching Engine

![Language](https://img.shields.io/badge/Language-C%2B%2B17-00599C)
![Protocol](https://img.shields.io/badge/Protocol-TCP%2FBinary-green)
![Performance](https://img.shields.io/badge/TPS-~820k-red)

A high-performance, multithreaded **Limit Order Book (LOB)** matching engine designed for High-Frequency Trading (HFT) simulations. It leverages **persistent TCP connections**, **binary packing**, and **lock-free atomic counters** to achieve sub-millisecond latency.

## ⚡ Performance Benchmarks

Running on **MacBook Pro (M3 Pro)** using `localhost` loopback:

| Metric | Result |
| :--- | :--- |
| **Orders Processed** | 10,000 |
| **Execution Time** | ~0.0122 seconds |
| **Throughput** | **~820,000 Orders/Second** |
| **Packet Loss** | 0% (Validated) |

*Benchmarks were conducted using the included Python load generator (`bot.py`) sending packed binary structs over a persistent socket connection.*

## 🔥 Key Features

### 1. Zero-Copy Binary Protocol
Instead of slow string parsing (e.g., "BUY 100 50"), the engine uses **16-byte packed structs**.
* **No Parsing Overhead:** The CPU casts raw bytes directly into data structures.
* **Memory Alignment:** Uses `__attribute__((packed))` to ensure byte-perfect transmission.

### 2. Multithreaded Architecture
* **Server Thread (Producer):** Handles TCP `accept()` and reads binary streams. Pushes orders to memory protected by Mutex/CV.
* **Engine Thread (Consumer):** Dedicated thread for order matching. Sleeps on a `std::condition_variable` when idle to save CPU cycles.

### 3. Memory Safety & Optimization
* **Smart Pointers:** Uses `std::unique_ptr` for automatic memory management, preventing memory leaks during high-load operations.
* **Persistent Connections:** The client connects once and streams thousands of orders, eliminating the TCP Handshake overhead (latency bottleneck).
* **Atomic Statistics:** Uses `std::atomic` counters for thread-safe performance monitoring without locking overhead.

## 🛠 Binary Protocol Specification

All orders are sent as a fixed **16-byte** packet (Little Endian):

```cpp
struct __attribute__((packed)) NetworkOrder {
    int32_t type;    // 0 = BUY, 1 = SELL (4 bytes)
    double  price;   // Limit Price       (8 bytes)
    int32_t amount;  // Quantity          (4 bytes)
};
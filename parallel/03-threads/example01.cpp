/**
 * @file example01.cpp
 * @author Pedro Perez
 * @brief Demonstrates parallel element-wise vector addition (`c = a + b`) using C++11 `std::thread` workers.
 *
 * @details Partitions two large integer arrays across `std::thread::hardware_concurrency()` threads
 *          via static block decomposition, performs element-wise summation concurrently over
 *          disjoint subranges, and measures average execution time across `N` benchmark runs.
 *          Compilation command: `g++ -std=c++11 -o app example01.cpp`
 *
 * @copyright Copyright (c) 2024 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <thread>
#include <cstddef>
#include "utils.h"

/**
 * @brief Number of elements in each host and device buffer (`1e8`, stored as `size_t` to prevent 32-bit integer overflow in byte-size calculations).
 */
const std::size_t SIZE = 100000000ULL; // 1e8

/**
 * @brief Number of worker threads queried from hardware concurrency at startup (falls back to 4 if unavailable).
 */
const int THREADS = (std::thread::hardware_concurrency() > 0)
                        ? static_cast<int>(std::thread::hardware_concurrency())
                        : 4;

/**
 * @brief Computes element-wise vector addition `c[i] = a[i] + b[i]` over the half-open index range `[start, end)`.
 *
 * @param[in]  start Inclusive starting index of the subrange assigned to the calling thread.
 * @param[in]  end   Exclusive ending index of the subrange assigned to the calling thread.
 * @param[out] c     Pointer to the destination output array.
 * @param[in]  a     Read-only pointer to the first input operand array.
 * @param[in]  b     Read-only pointer to the second input operand array.
 *
 * @pre `a`, `b`, and `c` must point to valid buffers of at least `end` elements, with `c` non-overlapping
 *      across concurrent worker ranges `[start, end)`.
 * @note Time complexity is O(end - start) and auxiliary space complexity is O(1).
 */
void add_vectors(int start, int end, int *c, const int *a, const int *b) {
    for (int i = start; i < end; i++) {
        c[i] = a[i] + b[i];
    }
}

/**
 * @brief Entry point of the parallel vector-addition benchmark.
 *
 * Allocates three `SIZE`-element integer arrays (`a`, `b`, `c`), initializes `a` and `b` via
 * `fill_array()`, partitions `[0, SIZE)` across `THREADS` worker threads using balanced block
 * distribution (`block_size + (i < remainder ? 1 : 0)`), runs `N` timed iterations (where `N`
 * is defined in `"utils.h"`), prints the resulting array preview and average runtime in
 * milliseconds, and releases heap allocations.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    int *a, *b, *c;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point startTime, endTime;
    double timeElapsed;

    int start, end, remainder, block_size;
    std::vector<std::thread> threads(THREADS);
    
    block_size = SIZE / THREADS;
    remainder = SIZE % THREADS;

    a = new int [SIZE];
    b = new int [SIZE];
    c = new int [SIZE];

    fill_array(a, SIZE);
    display_array("a:", a);
    fill_array(b, SIZE);
    display_array("b:", b);

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        startTime = std::chrono::steady_clock::now();

        start = 0;
        for (int i = 0; i < THREADS; i++) {
            end = start + block_size + ((i < remainder)? 1 : 0);
            threads[i] = std::thread(add_vectors, start, end, c, a, b);
            start = end;
        }

        for (int i = 0; i < THREADS; i++) {
            threads[i].join();
        }

        endTime = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(endTime - startTime).count();
    }
    display_array("c:", c);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] a;
    delete [] b;
    delete [] c;

    return 0;
}

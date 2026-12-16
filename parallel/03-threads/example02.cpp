/**
 * @file example02.cpp
 * @author Pedro Perez
 * @brief Demonstrates parallel in-place array search-and-replace (`X` -> `Y`) using C++11 `std::thread` workers.
 *
 * @details Partitions a large integer array across `std::thread::hardware_concurrency()` threads
 *          via static block decomposition, replaces every occurrence of target value `X` with `Y`
 *          concurrently over disjoint subranges without data races, and measures average execution
 *          time across `N` benchmark runs.
 *          Compilation command: `g++ -std=c++11 -o app example02.cpp`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <cstring>
#include <thread>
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
 * @brief Replaces every occurrence of `x` with `y` inside `array` over the half-open index range `[start, end)`.
 *
 * @param[in]     start Inclusive starting index of the subrange assigned to the calling thread.
 * @param[in]     end   Exclusive ending index of the half-open subrange assigned to the calling thread.
 * @param[in,out] array Pointer to the shared integer array modified in place over `[start, end)`.
 * @param[in]     x     Target integer value to search for.
 * @param[in]     y     Replacement integer value written where `array[i] == x`.
 *
 * @pre `array` must point to a valid buffer of at least `end` elements, with subranges `[start, end)`
 *      mutually disjoint across concurrent worker threads to avoid data races.
 * @note Time complexity is O(end - start) and auxiliary space complexity is O(1).
 */
void replace(int start, int end, int* array, int x, int y) {
    for (int i = start; i < end; i++) {
        if (array[i] == x) {
            array[i] = y;
        }
    }
}

/**
 * @brief Entry point of the parallel array-replacement benchmark.
 *
 * Allocates two `SIZE`-element integer buffers (`array` and `aux`), fills `array` with `1`s,
 * displays an initial preview via `display_array()`, and executes `N` timed iterations (where `N`
 * is defined in `"utils.h"`). In each iteration, copies `array` into `aux` via `std::memcpy()`,
 * partitions `[0, SIZE)` across `THREADS` worker threads using balanced block decomposition
 * (`block_size + (i < remainder ? 1 : 0)`), replaces all `1`s with `-1`s concurrently, records
 * elapsed wall-clock time in milliseconds, prints the final preview and average runtime, and
 * releases heap allocations.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 *
 * @warning `std::thread threads[THREADS];` declares a non-standard C++ Variable-Length Array (VLA)
 *          sized by runtime `THREADS` (accepted only as a GNU/Clang compiler extension).
 */
int main(int argc, char* argv[]) {
    int *array, *aux;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point startTime, endTime;
    double timeElapsed;

    int start, end, remainder, block_size;
    std::thread threads[THREADS];
    
    block_size = SIZE / THREADS;
    remainder = SIZE % THREADS;

    array = new int[SIZE];
    for (int i = 0; i < SIZE; i++) {
        array[i] = 1;
    }
    display_array("before", array);
    
    aux = new int[SIZE];

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        std::memcpy(aux, array, sizeof(int) * SIZE);
        
        startTime = std::chrono::steady_clock::now();

        start = 0;
        for (int i = 0; i < THREADS; i++) {
            end = start + block_size + ((i < remainder)? 1 : 0);
            threads[i] = std::thread(replace, start, end, aux, 1, -1);
            start = end;
        }

        for (int i = 0; i < THREADS; i++) {
            threads[i].join();
        }

        endTime = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(endTime - startTime).count();
    }
    
    display_array("after", aux);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] array;
    delete [] aux;
    
    return 0;
}
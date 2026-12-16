/**
 * @file example04.cpp
 * @author Pedro Perez
 * @brief Demonstrates parallel minimum-value reduction over an integer array using C++11 `std::thread` workers.
 *
 * @details Partitions a large integer array across `std::thread::hardware_concurrency()` threads
 *          via static block decomposition, computes thread-local partial minimums concurrently
 *          without data races, reduces partial results into the global minimum after joining all
 *          workers, and measures average execution time across `N` benchmark runs.
 *          Compilation command: `g++ -std=c++11 -o app example04.cpp`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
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
 * @brief Finds the minimum element in `array` over the half-open index range `[start, end)` and stores it in `result`.
 *
 * Scans `array[start .. end - 1]` using a thread-local accumulator (`local`) to avoid false sharing
 * on the shared output array during traversal, writing back to `result` once upon completion.
 *
 * @param[in]  start  Inclusive starting index of the subrange assigned to the calling thread.
 * @param[in]  end    Exclusive ending index of the half-open subrange assigned to the calling thread.
 * @param[in]  array  Pointer to the read-only input integer array.
 * @param[out] result Reference to the calling thread's dedicated slot in the partial-results buffer.
 *
 * @pre `start < end` (the assigned subrange must be non-empty, as `array[start]` is dereferenced unconditionally)
 *      and `array` must point to a valid buffer of at least `end` elements.
 * @note Time complexity is O(end - start) and auxiliary space complexity is O(1).
 */
void minimum(int start, int end, int *array, int &result) {
    int local = array[start];
    for (int i = start + 1; i < end; i++) {
        if (array[i] < local) {
            local = array[i];
        }
    }
    result = local;
}

/**
 * @brief Entry point of the parallel minimum-reduction benchmark.
 *
 * Allocates a `SIZE`-element integer array, populates it with pseudo-random values via
 * `random_array()`, displays a preview via `display_array()`, and executes `N` timed reduction
 * iterations (where `N` is defined in `"utils.h"`). In each iteration, partitions `[0, SIZE)`
 * across `THREADS` worker threads via balanced block decomposition (`block_size + (i < remainder ? 1 : 0)`),
 * collects per-thread partial minimums into `results[]` via `std::ref()`, joins each worker,
 * reduces the partial minimums into the global `result`, and reports the minimum value and
 * average runtime in milliseconds.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 *
 * @warning `std::thread threads[THREADS];` and `int results[THREADS];` declare non-standard C++
 *          Variable-Length Arrays (VLAs) sized by runtime `THREADS` (accepted only as a GNU/Clang
 *          compiler extension).
 * @warning Adjacent `int` elements in `results[THREADS]` share the same 64-byte CPU cache line, which
 *          can trigger false sharing when worker threads write their final partial minimums simultaneously.
 */
int main(int argc, char* argv[]) {
    int *array, result;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point startTime, endTime;
    double timeElapsed;

    int start, end, remainder, block_size;
    std::thread threads[THREADS];
    int results[THREADS];
    
    block_size = SIZE / THREADS;
    remainder = SIZE % THREADS;

    array = new int [SIZE];
    
    random_array(array, SIZE);
    display_array("array:", array);
    
    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        startTime = std::chrono::steady_clock::now();

        start = 0;
        for (int i = 0; i < THREADS; i++) {
            end = start + block_size + ((i < remainder)? 1 : 0);
            threads[i] = std::thread(minimum, start, end, array, std::ref(results[i]));
            start = end;
        }

        result = array[0];
        for (int i = 0; i < THREADS; i++) {
            threads[i].join();
            if (results[i] < result) {
                result = results[i];
            }
        }

        endTime = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(endTime - startTime).count();
    }
    std::cout << "result = " << result << "\n";
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] array;

    return 0;
}
/**
 * @file example05.cpp
 * @author Pedro Perez
 * @brief Demonstrates parallel Monte Carlo estimation of Pi ($\pi$) using C++11 `std::thread` workers.
 *
 * @details Partitions $N$ random 2D sample points in $[0, 1) \times [0, 1)$ across
 *          `std::thread::hardware_concurrency()` worker threads via static block decomposition.
 *          Each thread independently samples points using a `thread_local` PRNG (`std::mt19937`)
 *          and counts hits inside the inscribed unit quarter-circle ($x^2 + y^2 \le 1.0$) without
 *          lock contention; partial counts are summed after `join()` to estimate
 *          $\pi \approx 4.0 \cdot \frac{N_{\text{in}}}{N}$ and benchmark average runtime across `N` runs.
 *          Compilation command: `g++ -std=c++11 -o app example05.cpp`
 *
 * @see https://www.geogebra.org/m/cF7RwK3H Interactive geometric visualization of the Monte Carlo Pi approximation.
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <random>
#include <thread>
#include <functional>
#include "utils.h"

/**
 * @brief Base resolution factor used to compute `NUMBER_OF_POINTS` (`1e4`).
 */
const int INTERVAL = 10000; //1e4

/**
 * @brief Total number of random 2D sample points generated per estimation run (`1e8`, stored as `long long` to prevent 32-bit overflow).
 */
const long long NUMBER_OF_POINTS = static_cast<long long>(INTERVAL) * INTERVAL;

/**
 * @brief Number of worker threads queried from hardware concurrency at startup (falls back to 4 if unavailable).
 */
const int THREADS = (std::thread::hardware_concurrency() > 0)
                        ? static_cast<int>(std::thread::hardware_concurrency())
                        : 4;

/**
 * @brief Counts random 2D points $(x, y) \in [0.0, 1.0)^2$ falling inside the unit quarter-circle ($x^2 + y^2 \le 1.0$) for the range `[start, end)`.
 *
 * Uses a `thread_local` Mersenne Twister engine (`std::mt19937`) seeded once per thread via
 * `std::random_device` so concurrent worker threads sample independently without data races or
 * lock contention, writing the partial hit count to `result` upon completion.
 *
 * @param[in]  start  Inclusive starting sample index of the subrange assigned to the calling thread.
 * @param[in]  end    Exclusive ending sample index of the half-open subrange assigned to the calling thread.
 * @param[out] result Reference to the calling thread's dedicated slot in the partial-counts buffer.
 *
 * @note Time complexity is O(end - start) and auxiliary space complexity is O(1).
 * @warning `start`, `end`, and `result` are 32-bit `int` values, whereas `NUMBER_OF_POINTS` is
 *          `long long`; if `NUMBER_OF_POINTS > INT_MAX` (e.g., `INTERVAL >= 46341`), `start`, `end`,
 *          and `result` will overflow 32-bit signed integers.
 */
void aprox_pi(int start, int end, int &result) {
    thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<double> dist(0.0, 1.0);

    int count = 0;
    for (int i = start; i < end; i++) {
        double x = dist(rng);
        double y = dist(rng);
        double squareDist = (x * x) + (y * y);
        if (squareDist <= 1.0) {
            count++;
        }
    }
    result = count;
}

/**
 * @brief Entry point of the parallel Monte Carlo $\pi$ benchmark.
 *
 * Partitions `NUMBER_OF_POINTS` samples across `THREADS` worker threads via balanced block
 * decomposition (`block_size + (i < remainder ? 1 : 0)`), runs `N` timed iterations (where `N`
 * is defined in `"utils.h"`), sums per-thread hit counts into `count`, computes
 * $\pi \approx 4.0 \cdot \frac{\text{count}}{\text{NUMBER\_OF\_POINTS}}$, and prints the estimated
 * value (to 20 decimal places) alongside the average execution time in milliseconds.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 *
 * @warning `::ref(results[i])` qualifies `ref` in the global namespace (`::`) instead of `std::ref(results[i])`
 *          from `<functional>`; unless `"utils.h"` injects `std::ref` into the global namespace, this
 *          will fail to compile.
 * @warning `std::thread threads[THREADS];` and `int results[THREADS];` declare non-standard C++
 *          Variable-Length Arrays (VLAs) sized by runtime `THREADS`.
 * @warning `start`, `end`, `block_size`, `count`, and `results[]` are `int` variables even though
 *          `NUMBER_OF_POINTS` is `long long`, risking signed 32-bit overflow when scaling `INTERVAL`.
 */
int main(int argc, char* argv[]) {
    double result;
    int count;
    
    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point startTime, endTime;
    double timeElapsed;

    int start, end, remainder, block_size;
    std::thread threads[THREADS];
    int results[THREADS];
    
    block_size = NUMBER_OF_POINTS / THREADS;
    remainder = NUMBER_OF_POINTS % THREADS;
    
    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        startTime = std::chrono::steady_clock::now();

        start = 0;
        for (int i = 0; i < THREADS; i++) {
            end = start + block_size + ((i < remainder)? 1 : 0);
            threads[i] = std::thread(aprox_pi, start, end, std::ref(results[i]));
            start = end;
        }

        count = 0;
        for (int i = 0; i < THREADS; i++) {
            threads[i].join();
            count += results[i];
        }

        endTime = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(endTime - startTime).count();
    }
    result = ((double) (4.0 * count)) / ((double) NUMBER_OF_POINTS);
    std::cout << "result = " << std::fixed << std::setprecision(20)  << result << "\n";
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    return 0;
}
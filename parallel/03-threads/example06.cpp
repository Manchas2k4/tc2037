/**
 * @file example06.cpp
 * @author Pedro Perez
 * @brief Demonstrates parallel numerical integration via the left Riemann sum method using C++11 `std::thread` workers.
 *
 * @details Partitions the integration domain $[0, \pi]$ into $N$ uniform subintervals of width
 *          $\Delta x = \frac{\pi}{N}$ across `std::thread::hardware_concurrency()` worker threads
 *          using static block decomposition. Each thread evaluates the integrand $f(x) = \sin(x)$
 *          and accumulates its partial sum locally without lock contention; partial sums are
 *          combined and scaled by $\Delta x$ after `join()` to approximate $\int_{0}^{\pi} \sin(x)\,dx \approx 2$
 *          and measure average execution time across `N` benchmark runs.
 *          Compilation command: `g++ -std=c++11 -o app example06.cpp`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>
#include <functional>
#include "utils.h"

using namespace std;
using namespace std::chrono;

/**
 * @brief Upper limit of integration ($\pi$ truncated to 8 decimal places).
 */
const double PI = 3.14159265;

/**
 * @brief Total number of subintervals (rectangles) partitioning `[0, PI]` (`1e9`).
 */
const int RECTS = 1000000000; //1e9

/**
 * @brief Number of worker threads queried from hardware concurrency at startup (falls back to 4 if unavailable).
 */
const int THREADS = (std::thread::hardware_concurrency() > 0)
                        ? static_cast<int>(std::thread::hardware_concurrency())
                        : 4;

/**
 * @brief Integrand function $f(x) = \sin(x)$ evaluated at sample points across `[0, PI]`.
 *
 * @param[in] x Evaluation point in radians.
 * @return double Value of $\sin(x)$.
 */
double func(double x) {
    return std::sin(x);
}

/**
 * @brief Accumulates the unscaled left Riemann sum $\sum_{i=\text{start}}^{\text{end}-1} f(x + i \cdot \Delta x)$ for `[start, end)`.
 *
 * Evaluates `fn` at left-endpoint sample coordinates $x_i = x + i \cdot dx$ over the half-open
 * subinterval index range `[start, end)`, accumulating locally in `acum` before writing the
 * partial sum to `result`.
 *
 * @param[in]  start  Inclusive starting subinterval index assigned to the calling thread.
 * @param[in]  end    Exclusive ending subinterval index of the half-open range assigned to the calling thread.
 * @param[in]  x      Lower bound of the global integration domain (`0.0`).
 * @param[in]  dx     Uniform subinterval width $\Delta x = \frac{\pi}{\text{RECTS}}$.
 * @param[in]  fn     Function pointer to the real-valued integrand $f(x)$.
 * @param[out] result Reference to the calling thread's dedicated slot in the partial-sums buffer.
 *
 * @pre `fn` must be a valid, thread-safe (reentrant) function pointer.
 * @note Time complexity is O(end - start) and auxiliary space complexity is O(1).
 */
void integration(int start, int end, double x, double dx, 
        double (*fn) (double), double &result) {

    double acum = 0;
    for (int i = start; i < end; i++) {
        acum += fn(x + (i * dx));
    }
    result = acum;
}

/**
 * @brief Entry point of the parallel numerical integration benchmark.
 *
 * Approximates $\int_{0}^{\pi} \sin(x)\,dx \approx 2$ via a left Riemann sum over `RECTS`
 * uniform subintervals of width `dx = PI / RECTS`. Partitions `[0, RECTS)` across `THREADS`
 * worker threads using balanced block decomposition (`block_size + (i < remainder ? 1 : 0)`),
 * executes `N` timed iterations (where `N` is defined in `"utils.h"`), sums per-thread partial
 * accumulations into `acum`, scales by `dx`, and reports the approximated integral (to 20 decimal
 * places) alongside the average runtime in milliseconds.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 *
 * @warning `std::thread threads[THREADS];` and `double results[THREADS];` declare non-standard C++
 *          Variable-Length Arrays (VLAs) sized by runtime `THREADS` (accepted only as a GNU/Clang
 *          compiler extension).
 */
int main(int argc, char* argv[]) {
    double result, x, dx, acum;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point startTime, endTime;
    double timeElapsed;

    int start, end, remainder, block_size;
    std::thread threads[THREADS];
    double results[THREADS];
    
    block_size = RECTS / THREADS;
    remainder = RECTS % THREADS;

    x = 0;
    dx = PI / RECTS;
    
    cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        startTime = std::chrono::steady_clock::now();

        start = 0;
        for (int i = 0; i < THREADS; i++) {
            end = start + block_size + ((i < remainder)? 1 : 0);
            threads[i] = std::thread(integration, start, end, x, dx,
                    func, std::ref(results[i]));
            start = end;
        }

        acum = 0;
        for (int i = 0; i < THREADS; i++) {
            threads[i].join();
            acum += results[i];
        }

        endTime = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(endTime - startTime).count();
    }
    result = acum * dx;
    std::cout << "result = " << std::fixed << std::setprecision(20)  << result << "\n";
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    return 0;
}
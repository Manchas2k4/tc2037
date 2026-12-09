/**
 * @file example05.cpp
 * @author Pedro Perez
 * @brief Sequential Monte Carlo estimation of Pi ($\pi$) serving as a performance baseline for parallel speedup comparisons.
 *
 * @details Estimates $\pi$ by sampling $N$ uniformly distributed random points $(x, y)$ inside the
 *          unit square $[0, 1] \times [0, 1]$ and computing the ratio of points falling inside the
 *          inscribed unit quarter-circle ($x^2 + y^2 \le 1$), approximating $\pi \approx 4 \cdot \frac{N_{\text{in}}}{N}$
 *          in `O(N)` time and `O(1)` auxiliary space. Its measured execution time provides the
 *          single-threaded reference baseline ($T_1$) used to evaluate speedup and efficiency against
 *          parallel implementations (e.g., `std::thread`, OpenMP, or Intel TBB).
 *          Compilation command: `g++ -std=c++11 -o app example05.cpp`
 *
 * @see https://www.geogebra.org/m/cF7RwK3H Interactive geometric visualization of the Monte Carlo Pi approximation.
 *
 * @copyright Copyright (c) 2024 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <random>
#include "utils.h"

/**
 * @brief Base resolution factor used to compute `NUMBER_OF_POINTS` (`1e4`).
 */
const int INTERVAL = 10000; //1e4

/**
 * @brief Total number of random 2D sample points generated per estimation run (`1e8`, stored as `long long` to prevent 32-bit overflow).
 */
const int NUMBER_OF_POINTS = (INTERVAL * INTERVAL);

/**
 * @brief Approximates $\pi$ via Monte Carlo integration over the unit square $[0.0, 1.0) \times [0.0, 1.0)$.
 *
 * Uses a Mersenne Twister engine (`std::mt19937`) seeded once per thread via `std::random_device`
 * and a continuous `std::uniform_real_distribution<double>(0.0, 1.0)` to sample `numberOfPoints`
 * independent 2D points $(x, y)$, counting those inside the unit quarter-circle ($x^2 + y^2 \le 1.0$)
 * and returning $4.0 \cdot \frac{\text{count}}{\text{numberOfPoints}}$.
 *
 * @param[in] numberOfPoints Total number of random 2D points to sample.
 * @return double Estimated value of $\pi$.
 *
 * @note Time complexity is O(numberOfPoints) and auxiliary space complexity is O(1).
 */
double aprox_pi(int numberOfPoints) {
    thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<double> dist(0.0, 1.0);

    int count = 0;
    for (int i = 0; i < numberOfPoints; i++) {
        double x = dist(rng);
        double y = dist(rng);
        double squareDist = (x * x) + (y * y);
        if (squareDist <= 1.0) {
            count++;
        }
    }
    return (4.0 * static_cast<double>(count)) / static_cast<double>(numberOfPoints);
}

/**
 * @brief Entry point of the sequential Monte Carlo $\pi$ benchmark.
 *
 * Executes `aprox_pi(NUMBER_OF_POINTS)` across `N` timed iterations (where `N` is defined in
 * `"utils.h"`), accumulates wall-clock runtime using `std::chrono::steady_clock`, and prints the
 * last $\pi$ approximation (to 20 decimal places) alongside the average execution time in milliseconds.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    double result;
    
    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        start = std::chrono::steady_clock::now();

        result = aprox_pi(NUMBER_OF_POINTS);

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }
    std::cout << "result = " << std::fixed << std::setprecision(20)  << result << "\n";
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    return 0;
}
/**
 * @file example06.cpp
 * @author Pedro Perez
 * @brief Sequential baseline implementation of numerical integration over a defined interval for parallel speedup benchmarking.
 *
 * @details Approximates a definite integral single-threaded (e.g., via Riemann sum subdivision) to measure
 *          the sequential execution time (`T_seq`) used as the baseline reference for evaluating speedup
 *          and parallel efficiency in subsequent multithreaded implementations (C++11 or later).
 *          Compilation command: `g++ -std=c++11 -O2 example06.cpp -o app`
 *
 * @copyright Copyright (c) 2024 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <algorithm>
#include <chrono>
#include <cmath>
#include "utils.h"

/**
 * @brief Approximation of the mathematical constant pi used as the upper integration limit.
 */
const double PI = 3.14159265;

/**
 * @brief Number of subintervals (rectangles) used to partition the integration domain (`1e9`).
 */
const int RECTS = 1000000000; //1e9

/**
 * @brief Computes the square of a floating-point value (`f(x) = x^2`).
 *
 * Provided as an auxiliary integrand callback compatible with `integration()`.
 *
 * @param[in] x Input scalar value.
 * @return double The squared value `x * x`.
 *
 * @note Time complexity is O(1) and auxiliary space complexity is O(1).
 */
double square(double x) {
    return x * x;
}

/**
 * @brief Approximates a definite integral using a sequential left Riemann sum.
 *
 * Partitions the domain starting at `x` into `rects` subintervals of width `dx`, evaluates
 * the integrand `fn` at the left endpoint `x + (i * dx)` of each subinterval `i` in
 * `[0, rects - 1]`, accumulates the heights, and multiplies the total sum by `dx`.
 *
 * @param[in] rects Number of rectangular subdivisions to evaluate.
 * @param[in] x     Lower bound of the integration interval.
 * @param[in] dx    Width of each subinterval (`(upper_bound - lower_bound) / rects`).
 * @param[in] fn    Pointer to the unary integrand function `double fn(double)`.
 * @return double Approximated value of the definite integral over `[x, x + rects * dx]`.
 *
 * @pre `fn` must be a valid non-null function pointer defined over `[x, x + rects * dx]`.
 * @pre `rects >= 0`.
 * @warning Passing a null function pointer `fn` results in undefined behavior when invoked.
 * @warning Accumulating `1e9` floating-point terms sequentially in `double` incurs rounding drift;
 *          pairwise or Kahan summation yields higher numerical accuracy at large `rects`.
 * @note Time complexity is O(rects) and auxiliary space complexity is O(1).
 */
double integration(int rects, double x, double dx, double (*fn) (double)) {
    double acum;

    acum = 0;
    for (int i = 0; i < rects; i++) {
        acum += fn(x + (i * dx));
    }
    acum = acum * dx;
    return acum;
}

/**
 * @brief Entry point of the application.
 *
 * Configures the integration domain `[0, PI]` partitioned into `RECTS` subintervals of width
 * `dx = PI / RECTS`, benchmarks `integration(RECTS, 0, dx, sin)` across `N` iterations
 * (with `N` defined in `utils.h`) using `std::chrono::steady_clock`, prints the approximated
 * integral (`~2.0`) to 20 decimal places along with the average execution time in milliseconds.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    double result, x, dx;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    x = 0;
    dx = PI / RECTS;

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        start = std::chrono::steady_clock::now();

        result = integration(RECTS, 0, dx, std::sin);

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }
    std::cout << "result = " << std::fixed << std::setprecision(20)  << result << "\n";
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    return 0;
}

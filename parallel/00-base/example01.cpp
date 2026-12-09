/**
 * @file example01.cpp
 * @author Pedro Perez
 * @brief Sequential baseline implementation of element-wise vector addition for parallel speedup benchmarking.
 *
 * @details Measures the execution time of single-threaded vector addition to establish a sequential
 *          reference baseline (`T_seq`) used to compute speedup and efficiency metrics against
 *          multithreaded or parallel implementations in C++11 or later.
 *          Compilation command: `g++ -std=c++11 example01.cpp -o app`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include "utils.h"

/**
 * @brief Number of elements in each dynamically allocated integer array (`1e9`).
 *
 * @note Allocating three `int` arrays of `SIZE` elements (assuming 32-bit `int`) requires
 *       approximately `3 * 4 GB = 12 GB` of contiguous virtual/physical RAM.
 */
const int SIZE = 1000000000; // 1e9

/**
 * @brief Performs sequential element-wise addition of two integer arrays (`c[i] = a[i] + b[i]`).
 *
 * Iterates linearly from index `0` to `size - 1`, storing the sum of corresponding elements
 * from input arrays `a` and `b` into output array `c`.
 *
 * @param[out] c Pointer to the destination array where element-wise sums are written.
 * @param[in]  a Pointer to the first source operand array.
 * @param[in]  b Pointer to the second source operand array.
 * @param[in]  size Number of elements to process across `a`, `b`, and `c`.
 *
 * @pre `a`, `b`, and `c` must point to valid allocated buffers of at least `size` elements.
 * @pre `size >= 0`.
 * @warning No bounds checking is performed, and signed integer overflow (`a[i] + b[i]`)
 *          results in undefined behavior in C++.
 * @note Time complexity is O(size) and auxiliary space complexity is O(1).
 */
void add_vector(int *c, int *a, int *b, int size) {
    for (int i = 0; i < size; i++) {
        c[i] = a[i] + b[i];
    }
}

/**
 * @brief Entry point of the application.
 *
 * Allocates three dynamic arrays (`a`, `b`, `c`) of `SIZE` elements, populates `a` and `b`
 * via `fill_array()` (declared in `utils.h`), previews their initial elements with `display_array()`,
 * benchmarks `add_vector()` across `N` iterations (with `N` defined in `utils.h`) using
 * `high_resolution_clock`, displays a preview of `c` and the average execution time in milliseconds,
 * and deallocates the heap buffers.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion and memory cleanup.
 *
 * @throws std::bad_alloc If the system lacks sufficient contiguous memory to allocate `a`, `b`, or `c`
 *                        (~4 GB each, ~12 GB total).
 */
int main(int argc, char* argv[]) {
    int *a, *b, *c;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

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
        start = std::chrono::steady_clock::now();

        add_vector(c, a, b, SIZE);

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }
    display_array("c:", c);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] a;
    delete [] b;
    delete [] c;

    return 0;
}
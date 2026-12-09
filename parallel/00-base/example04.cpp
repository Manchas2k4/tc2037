/**
 * @file example04.cpp
 * @author Pedro Perez
 * @brief Sequential baseline implementation for finding the minimum element in an array for parallel speedup benchmarking.
 *
 * @details Scans an integer array linearly to determine its minimum value (`T_seq`).
 *          This single-threaded execution time serves as the baseline reference to evaluate
 *          speedup and parallel efficiency in subsequent multithreaded reduction implementations (C++11 or later).
 *          Compilation command: `g++ -std=c++11 example04.cpp -o app`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <climits>
#include "utils.h"

/**
 * @brief Number of elements in the dynamically allocated integer array (`1e9`).
 *
 * @note Allocating an `int` array of `SIZE` elements (assuming 32-bit `int`) requires
 *       approximately `4 GB` of contiguous virtual/physical RAM.
 */
const int SIZE = 1000000000; // 1e9

/**
 * @brief Finds the minimum integer value in an array via linear scan.
 *
 * Initializes `result` with `array[0]` and iterates sequentially from index `0` to `size - 1`,
 * updating `result` whenever an element smaller than the current minimum is encountered.
 *
 * @param[in] array Pointer to the input integer buffer to inspect.
 * @param[in] size  Number of elements in `array`.
 * @return int The smallest integer value found in `array[0 .. size - 1]`.
 *
 * @pre `array` must point to a valid allocated buffer of at least `size` elements.
 * @pre `size >= 1` (dereferences `array[0]` unconditionally prior to the loop).
 * @warning Passing `size <= 0` or a null pointer causes an out-of-bounds read (`array[0]`)
 *          and undefined behavior.
 * @note Time complexity is O(size) and auxiliary space complexity is O(1).
 */
int minimum(int *array, int size) {
    int result = array[0];
    for (int i = 0; i < size; i++) {
        if (array[i] < result) {
            result = array[i];
        }
    }
    return result;
}

/**
 * @brief Entry point of the application.
 *
 * Allocates a dynamic array of `SIZE` integers (~4 GB), populates it with pseudo-random values
 * via `random_array()` (declared in `utils.h`), previews initial elements with `display_array()`,
 * benchmarks `minimum()` across `N` iterations (with `N` defined in `utils.h`) using
 * `std::chrono::steady_clock`, prints the minimum value found along with the average execution
 * time in milliseconds, and deallocates the heap buffer.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion and memory cleanup.
 *
 * @throws std::bad_alloc If the system lacks sufficient contiguous memory to allocate `array` (~4 GB).
 */
int main(int argc, char* argv[]) {
    int *array, result;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    array = new int [SIZE];
    
    random_array(array, SIZE);
    display_array("array:", array);

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        start = std::chrono::steady_clock::now();

        result = minimum(array, SIZE);

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }
    std::cout << "result = " << result << "\n";
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] array;

    return 0;
}

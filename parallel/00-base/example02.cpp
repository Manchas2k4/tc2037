/**
 * @file example02.cpp
 * @author Pedro Perez
 * @brief Sequential baseline implementation of in-place array element search-and-replace for parallel speedup benchmarking.
 *
 * @details Scans an integer array sequentially to locate all occurrences of target value `X` and replace them
 *          with `Y`. The measured single-threaded execution time (`T_seq`) serves as the baseline to evaluate
 *          speedup and parallel efficiency in subsequent multithreaded implementations (C++11 or later).
 *          Compilation command: `g++ -std=c++11 example02.cpp -o app`
 *
 * @copyright Copyright (c) 2024 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <cstring>
#include "utils.h"

/**
 * @brief Number of elements in the dynamically allocated integer arrays (`1e9`).
 *
 * @note Allocating two `int` arrays of `SIZE` elements (assuming 32-bit `int`) requires
 *       approximately `2 * 4 GB = 8 GB` of contiguous virtual/physical RAM.
 */
const int SIZE = 1000000000; //1e9

/**
 * @brief Replaces every occurrence of value `x` with `y` in an integer array in-place.
 *
 * Scans elements sequentially from index `0` to `size - 1`, overwriting `array[i]` with `y`
 * whenever `array[i] == x`.
 *
 * @param[in,out] array Pointer to the target integer buffer modified in-place.
 * @param[in]     size  Number of elements to inspect in `array`.
 * @param[in]     x     Target value to search for and replace.
 * @param[in]     y     Replacement value written at matching positions.
 *
 * @pre `array` must point to a valid allocated buffer of at least `size` elements.
 * @pre `size >= 0`.
 * @warning No bounds checking is performed.
 * @note Time complexity is O(size) and auxiliary space complexity is O(1).
 */
void replace(int *array, int size, int x, int y) {
    int i;

    for (i = 0; i < size; i++) {
        if (array[i] == x) {
            array[i] = y;
        }
    }
}

/**
 * @brief Entry point of the application.
 *
 * Allocates two dynamic arrays (`array` and `aux`) of `SIZE` elements, initializes `array` with `1`,
 * previews its contents via `display_array()`, benchmarks `replace(aux, SIZE, 1, -1)` across `N`
 * iterations (resetting `aux` from `array` via `std::memcpy` before each timed run), prints a preview
 * of `aux` and the average execution time in milliseconds, and deallocates memory.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful execution.
 *
 * @warning Contains syntax/compilation errors: an extra closing brace `}` after the benchmark loop,
 *          unqualified `fixed` and `setprecision` without `std::`, and a memory leak because `delete [] aux;`
 *          is missing before `return 0;`.
 * @throws std::bad_alloc If the system lacks sufficient contiguous memory to allocate `array` or `aux`
 *                        (~4 GB each, ~8 GB total).
 */
int main(int argc, char* argv[]) {
    int *array, *aux;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    array = new int[SIZE];
    for (int i = 0; i < SIZE; i++) {
        array[i] = 1;
    }
    display_array("before", array);
    
    aux = new int[SIZE];

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        memcpy(aux, array, sizeof(int) * SIZE);
        
        start = std::chrono::steady_clock::now();

        replace(aux, SIZE, 1, -1);

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }
    
    display_array("after", aux);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] array;
    
    return 0;
}
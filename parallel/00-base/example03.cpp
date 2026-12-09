/**
 * @file example03.cpp
 * @author Pedro Perez
 * @brief Sequential baseline implementation of dense matrix-vector multiplication (`c = M * b`) for parallel speedup benchmarking.
 *
 * @details Measures the single-threaded execution time (`T_seq`) of multiplying a flattened
 *          row-major matrix by a vector. This baseline serves as the reference to evaluate
 *          speedup and parallel efficiency in subsequent multithreaded implementations (C++11 or later).
 *          Compilation command: `g++ -std=c++11 example03.cpp -o app`
 *
 * @copyright Copyright (c) 2024 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include "utils.h"

/**
 * @brief Number of rows in the flattened matrix `m` and length of output vector `c`.
 */
const int RENS = 30000;

/**
 * @brief Number of columns in the flattened matrix `m` and length of input vector `b`.
 *
 * @note A dense `RENS x COLS` (`30,000 x 30,000 = 900,000,000`) matrix of 32-bit `int`
 *       elements requires approximately `3.6 GB` of contiguous heap memory.
 */
const int COLS = 30000;

/**
 * @brief Performs sequential matrix-vector multiplication (`c = m * b`) on a flattened row-major matrix.
 *
 * Computes each output element `c[i]` as the dot product of row `i` of `m` (`m[i * COLS + 0..COLS-1]`)
 * and vector `b` (`b[0..COLS-1]`).
 *
 * @param[in]  m Read-only pointer to the flattened row-major matrix of dimensions `RENS x COLS`.
 * @param[in]  b Read-only pointer to the input vector of length `COLS`.
 * @param[out] c Pointer to the output vector of length `RENS`.
 *
 * @pre `m` must point to a valid allocated buffer of at least `RENS * COLS` elements.
 * @pre `b` must point to a valid allocated buffer of at least `COLS` elements.
 * @pre `c` must point to a valid allocated buffer of at least `RENS` elements.
 * @warning Signed integer overflow in `acum` (`int`) results in undefined behavior if dot-product sums exceed `INT_MAX`.
 * @note Time complexity is O(RENS * COLS) and auxiliary space complexity is O(1).
 */
void matrix_vector(const int *m, const int *b, int *c) {
    int acum;

    for (int i = 0; i < RENS; i++) {
        acum = 0;
        for (int j = 0; j < COLS; j++) {
            acum += (m[(i * COLS) + j] * b[j]);
        }
        c[i] = acum;
    }
}

/**
 * @brief Entry point of the application.
 *
 * Allocates dynamic buffers for the flattened matrix `m` (`RENS * COLS` elements), input vector
 * `b` (`COLS` elements), and output vector `c` (`RENS` elements); initializes `m[i, j] = j + 1`
 * and `b[j] = 1`; benchmarks `matrix_vector()` across `N` iterations (with `N` defined in `utils.h`)
 * using `std::chrono::steady_clock`; previews the resulting vector `c` via `display_array()`;
 * reports the average execution time in milliseconds; and deallocates all heap buffers.
 *
 * @return int Returns 0 upon successful completion and memory cleanup.
 *
 * @throws std::bad_alloc If the system lacks sufficient contiguous memory to allocate `m`, `b`, or `c`
 *                        (~3.6 GB total).
 */
int main() {
    int *m, *b, *c;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    m = new int[RENS * COLS];
    b = new int[COLS];
    c = new int[RENS];

    for (int i = 0; i < RENS; i++) {
        for (int j = 0; j < COLS; j++) {
            m[(i * COLS) + j] = (j + 1);
        }
    }

    for (int j = 0; j < COLS; j++) {
        b[j] = 1;
    }

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        start = std::chrono::steady_clock::now();

        matrix_vector(m, b, c);

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }
    display_array("c:", c);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] m;
    delete [] b;
    delete [] c;

    return 0;
}
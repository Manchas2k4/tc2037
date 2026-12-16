/**
 * @file example03.cpp
 * @author Pedro Perez
 * @brief Demonstrates parallel dense matrix-vector multiplication (`y = A * x`) using C++11 `std::thread` workers.
 *
 * @details Partitions matrix rows across `std::thread::hardware_concurrency()` threads via static
 *          row-block decomposition, computes dot products for each assigned row concurrently with
 *          disjoint output writes (avoiding race conditions), and measures average execution time
 *          across `N` benchmark runs.
 *          Compilation command: `g++ -std=c++11 -o app example03.cpp`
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
 * @brief Number of worker threads queried from hardware concurrency at startup (falls back to 4 if unavailable).
 */
const int THREADS = (std::thread::hardware_concurrency() > 0)
                        ? static_cast<int>(std::thread::hardware_concurrency())
                        : 4;


void matrix_vector(int start, int end, int *m, int *b, int *c) {
    for (int i = start; i < end; i++) {
        int acum = 0;
        for (int j = 0; j < COLS; j++) {
            acum += (m[(i * COLS) + j] * b[j]);
        }
        c[i] = acum;
    }
}

int main(int argc, char* argv[]) {
    int *m, *b, *c;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point startTime, endTime;
    double timeElapsed;

    int start, end, remainder, block_size;
    std::thread threads[THREADS];
    
    block_size = RENS / THREADS;
    remainder = RENS % THREADS;

    m = new int[RENS * COLS];
    b = new int[COLS];
    c = new int[RENS];

    for (int i = 0; i < RENS; i++) {
        for (int j = 0; j < COLS; j++) {
            m[(i * COLS) + j] = (j + 1);
        }
        b[i] = 1;
    }
    
    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        startTime = std::chrono::steady_clock::now();

        start = 0;
        for (int i = 0; i < THREADS; i++) {
            end = start + block_size + ((i < remainder)? 1 : 0);
            threads[i] = std::thread(matrix_vector, start, end, m, b, c);
            start = end;
        }

        for (int i = 0; i < THREADS; i++) {
            threads[i].join();
        }

        endTime = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(endTime - startTime).count();
    }
    display_array("c:", c);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] m;
    delete [] b;
    delete [] c;

    return 0;
}

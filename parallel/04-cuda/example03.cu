/**
 * @file example03.cu
 * @author Pedro Perez
 * @brief Demonstrates parallel dense matrix-vector multiplication (`c = m * b`) on an NVIDIA GPU using CUDA.
 *
 * @details Allocates host and device buffers for a row-major `RENS x COLS` integer matrix `m`,
 *          an input vector `b`, and an output vector `c`. Transfers `m` and `b` to GPU global
 *          memory (`cudaMemcpyHostToDevice`), launches a CUDA `__global__` row-wise grid-stride
 *          matrix-vector kernel across `N` timed benchmark iterations, copies the resulting vector
 *          `c` back to host memory (`cudaMemcpyDeviceToHost`), and reports the average kernel
 *          runtime in milliseconds.
 *          Compilation command: `nvcc -std=c++11 -arch=sm_75 -o app example03.cu`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <cstddef>
#include <algorithm>
#include "utils.h"
#include <cuda_runtime.h>

/**
 * @brief Number of rows in matrix `m` and length of output vector `c` (`30,000`, stored as `std::size_t` to prevent 32-bit overflow).
 */
const std::size_t RENS = 30000ULL;

/**
 * @brief Number of columns in matrix `m` and length of input vector `b` (`30,000`, stored as `std::size_t` to prevent 32-bit overflow).
 */
const std::size_t COLS = 30000ULL;

/**
 * @brief Number of threads per 1D CUDA thread block (`512`, equivalent to 16 warps per block).
 */
const int THREADS = 512;

/**
 * @brief CUDA device kernel that computes dense matrix-vector product `c[row] = sum_j m[row][j] * b[j]` across grid-stride rows.
 *
 * Assigns each thread a row index `index = threadIdx.x + blockIdx.x * blockDim.x` and iterates
 * through rows in strides of `blockDim.x * gridDim.x` while `index < RENS`. For each assigned row,
 * accumulates the dot product across all `COLS` columns and stores the result in `c[index]`.
 *
 * @param[in]  m Pointer to the row-major flattened `RENS x COLS` integer matrix in GPU global memory.
 * @param[in]  b Pointer to the `COLS`-element input integer vector in GPU global memory.
 * @param[out] c Pointer to the `RENS`-element output integer vector in GPU global memory.
 *
 * @pre `m` must point to a valid device allocation of `RENS * COLS` elements, `b` to `COLS` elements,
 *      and `c` to `RENS` elements.
 * @note Total arithmetic work across the grid is O(RENS * COLS) (O((RENS / (BLOCKS * THREADS)) * COLS)
 *       per thread) and auxiliary space complexity is O(1).
 * @warning Indexing bug inside the inner loop: `(m[index * COLS] + j)` adds scalar `j` to the
 *          first element of row `index` instead of indexing `m[(index * COLS) + j]`.
 * @warning `index * COLS` evaluates as 32-bit signed `int` (`30,000 * 30,000 = 900,000,000` fits
 *          within `INT_MAX`, but overflows if `RENS * COLS > 2,147,483,647`).
 */
__global__ void matrix_vector(int *m, int *b, int *c) {
    int index;

    index = threadIdx.x + (blockIdx.x * blockDim.x);

    while (index < RENS) {
        int acum = 0;
        for (int j = 0; j < COLS; j++) {
            acum += (m[index * COLS] + j) * b[j];
        }
        c[index] = acum;

        index += (blockDim.x * gridDim.x); 
    }
}

/**
 * @brief Entry point of the CUDA dense matrix-vector multiplication benchmark.
 *
 * Allocates host buffers (`m` of size `RENS * COLS` = 900M elements / ~3.6 GB, `b` of size `COLS`,
 * and `c` of size `RENS`), populates each row of `m` with `1 .. COLS` and `b` with `1`s, queries
 * the active GPU's Streaming Multiprocessor count (`cudaDevAttrMultiProcessorCount`) to size
 * `BLOCKS`, allocates device memory (`deviceM`, `deviceB`, `deviceC`), copies `m` and `b` from
 * host to device (`cudaMemcpyHostToDevice`), executes `N` timed, synchronized launches of
 * `matrix_vector<<<BLOCKS, THREADS>>>` (where `N` is defined in `"utils.h"`), transfers `c` back
 * to host (`cudaMemcpyDeviceToHost`), displays output preview and average execution time in
 * milliseconds, and frees all host and device allocations.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    int *m, *b, *c;
    int *deviceM, *deviceB, *deviceC;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    int numSMs = 0;
    cudaDeviceGetAttribute(&numSMs, cudaDevAttrMultiProcessorCount, 0);

    const size_t maxBlocks = (SIZE + THREADS - 1) / THREADS;
    const size_t targetBlocks = (numSMs > 0) ? (32 * numSMs) : 32;
    const int BLOCKS = std::min<size_t>(maxBlocks, targetBlocks);

    m = new int[RENS * COLS];
    b = new int[COLS];
    c = new int[RENS];

    for (std::size_t i = 0; i < RENS; i++) {
        for (std::size_t j = 0; j < COLS; j++) {
            m[(i * COLS) + j] = (j + 1);
        }
    }
    for (std::size_t j = 0; j < COLS; j++) {
        b[j] = 1;
    }

    cudaMalloc((void**) &deviceM, (RENS * COLS) * sizeof(int));
    cudaMalloc((void**) &deviceB, COLS * sizeof(int));
    cudaMalloc((void**) &deviceC, RENS * sizeof(int));

    cudaMemcpy(deviceM, m, (RENS * COLS) * sizeof(int), cudaMemcpyHostToDevice);
    cudaMemcpy(deviceB, b, COLS * sizeof(int), cudaMemcpyHostToDevice);

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        start = std::chrono::steady_clock::now();

        matrix_vector<<<BLOCKS, THREADS>>>(deviceM, deviceB, deviceC);
        cudaDeviceSynchronize();

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }
    cudaMemcpy(c, deviceC, RENS * sizeof(int), cudaMemcpyDeviceToHost);

    display_array("c:", c);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] m;
    delete [] b;
    delete [] c;

    cudaFree(deviceM);
    cudaFree(deviceB);
    cudaFree(deviceC);
    
    return 0;
}
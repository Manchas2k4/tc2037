/**
 * @file example06.cu
 * @author Pedro Perez
 * @brief Demonstrates parallel numerical integration ($\int_{0}^{\pi} \sin(x)\,dx \approx 2$) on an NVIDIA GPU using CUDA.
 *
 * @details Allocates host and device double-precision buffers for per-block partial sums, launches
 *          a CUDA `__global__` two-stage integration kernel (`integration()`, combining grid-stride
 *          Riemann rectangle summation with intra-block `__shared__` memory binary tree reduction)
 *          across `N` timed benchmark iterations, copies per-block partial sums back to host memory
 *          (`cudaMemcpyDeviceToHost`), completes the final summation and step-width scaling (`acum * dx`)
 *          on the CPU, and reports the integral approximation alongside average kernel runtime in
 *          milliseconds.
 *          Compilation command: `nvcc -std=c++11 -arch=sm_75 -o app example06.cu`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <algorithm>
#include <cstddef>
#include "utils.h"
#include <cuda_runtime.h>

/**
 * @brief Double-precision value of $\pi$ used as the upper integration limit.
 */
const double PI = 3.14159265358979323846;

/**
 * @brief Total number of Riemann rectangles (`1e9`, `1,000,000,000`) subdividing the integration interval.
 */
const int RECTS = 1000000000; //1e9

/**
 * @brief Number of threads per 1D CUDA thread block (`512`, a power of two required for tree reduction).
 */
const int THREADS = 512;

/**
 * @brief CUDA device kernel that accumulates partial Riemann sums of $\sin(x + k \cdot dx)$ per thread block.
 *
 * Executes in two phases:
 * 1. **Grid-stride Riemann summation:** Each thread starts at global index
 *    `index = threadIdx.x + blockIdx.x * blockDim.x`, advances by `blockDim.x * gridDim.x` while
 *    `index < RECTS`, evaluates `sin(x + (index * dx))` in double precision, accumulates the sum
 *    in `acum`, and stores `acum` in shared memory `cache[threadIdx.x]`.
 * 2. **Intra-block binary tree reduction:** Synchronizes all threads in the block (`__syncthreads()`)
 *    and halves the active thread stride `i` from `blockDim.x / 2` down to `1`, summing pairwise
 *    partial accumulations into `cache[0]`. Thread `0` writes the block sum to `results[blockIdx.x]`.
 *
 * @param[in]  x       Lower bound of the integration interval (passed by value).
 * @param[in]  dx      Width of each subinterval `(PI - x) / RECTS` (passed by value).
 * @param[out] results Pointer to the `gridDim.x`-element output array in GPU global memory storing
 *                     each block's partial sum of function evaluations.
 *
 * @pre `results` must point to a valid device allocation of at least `gridDim.x` elements, and
 *      `blockDim.x` must equal `THREADS` (a power of two).
 * @note Total arithmetic work across the grid is O(RECTS) with O(log(THREADS)) parallel reduction
 *       depth per block and O(THREADS) static `__shared__` memory per block.
 */
__global__ void integration(double x, double dx, double *results) {
    __shared__ double cache[THREADS];

    int index = threadIdx.x + (blockIdx.x * blockDim.x);
    int cacheIndex = threadIdx.x;

    double acum = 0;
    while (index < RECTS) {
        acum += sin( x + (index * dx) );
        index += blockDim.x * gridDim.x;
    }

    cache[cacheIndex] = acum;

    __syncthreads();

    int i = blockDim.x / 2;
    while (i > 0) {
        if (cacheIndex < i) {
            cache[cacheIndex] += cache[cacheIndex + i];
        }
        __syncthreads();
        i /= 2;
    }

    if (cacheIndex == 0) {
        results[blockIdx.x] = cache[cacheIndex];
    }
}

/**
 * @brief Entry point of the parallel CUDA numerical integration benchmark.
 *
 * Queries the active GPU's Streaming Multiprocessor count (`cudaDevAttrMultiProcessorCount`) to
 * size `BLOCKS` (`32 * numSMs`, clamped to at most `(RECTS + THREADS - 1) / THREADS`), computes
 * double-precision step size `dx = (PI - x) / RECTS`, allocates host (`results`) and device
 * (`deviceResults`) buffers, executes `N` timed, synchronized launches of
 * `integration<<<BLOCKS, THREADS>>>` (where `N` is defined in `"utils.h"`), transfers per-block
 * partial sums back to host (`cudaMemcpyDeviceToHost`), sums all block results on the CPU,
 * multiplies by `dx` to obtain the integral approximation, prints the result (20 decimal places)
 * and average kernel execution time in milliseconds, and frees all allocations.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    double *results, *deviceResults;
    
    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    int numSMs = 0;
    cudaDeviceGetAttribute(&numSMs, cudaDevAttrMultiProcessorCount, 0);

    const size_t maxBlocks = (RECTS + THREADS - 1) / THREADS;
    const size_t targetBlocks = (numSMs > 0) ? (32 * numSMs) : 32;
    const int BLOCKS = std::min<size_t>(maxBlocks, targetBlocks);

    double x = 0;
    double dx = (PI - x) / RECTS;

    results = new double[BLOCKS];

    cudaMalloc( (void**) &deviceResults, BLOCKS * sizeof(double));

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        start = std::chrono::steady_clock::now();

        integration<<<BLOCKS, THREADS>>> (x, dx, deviceResults);
        cudaDeviceSynchronize();

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }

    cudaMemcpy(results, deviceResults, BLOCKS * sizeof(double), cudaMemcpyDeviceToHost);

    double acum = 0;
    for (int i = 0; i < BLOCKS; i++) {
        acum += results[i];
    }

    std::cout << "result = " << std::fixed << std::setprecision(20)  << (acum * dx) << "\n";
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    cudaFree(deviceResults);

    delete [] results;

    return 0;
}
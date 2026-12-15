/**
 * @file example01b.cu
 * @author Pedro Perez
 * @brief Demonstrates parallel element-wise vector addition (`c[i] = a[i] + b[i]`) on an NVIDIA GPU using CUDA.
 *
 * @details Allocates host and device buffers for two input vectors `a`, `b` and an output vector `c`,
 *          transfers `a` and `b` to GPU global memory (`cudaMemcpyHostToDevice`), launches a CUDA
 *          `__global__` vector-addition kernel across `N` timed benchmark iterations, copies the
 *          resulting vector `c` back to host memory (`cudaMemcpyDeviceToHost`), and reports the
 *          average kernel runtime in milliseconds.
 *          Compilation command: `nvcc -std=c++11 -arch=sm_75 -o app example01b.cu`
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
 * @brief Number of elements in each host and device buffer (`1e8`, stored as `size_t` to prevent 32-bit integer overflow in byte-size calculations).
 */
const std::size_t SIZE = 100000000ULL; // 1e8

/**
 * @brief Number of threads per 1D CUDA thread block (`512`, equivalent to 16 warps per block).
 */
const int THREADS = 512;

/**
 * @brief CUDA device kernel that computes element-wise vector addition `result[i] = a[i] + b[i]` via a grid-stride loop.
 *
 * Computes each thread's initial 64-bit global index `index = threadIdx.x + blockIdx.x * blockDim.x`
 * and advances by the total grid stride `blockDim.x * gridDim.x` until `index >= SIZE`, enabling
 * an SM-scaled grid (`BLOCKS * THREADS` threads) to process arbitrarily large vectors with
 * coalesced global memory accesses.
 *
 * @param[out] result Pointer to the output integer array in GPU global memory.
 * @param[in]  a      Pointer to the first input integer array in GPU global memory.
 * @param[in]  b      Pointer to the second input integer array in GPU global memory.
 *
 * @pre `result`, `a`, and `b` must point to valid device allocations of at least `SIZE` elements.
 * @note Total work across the grid is O(SIZE) (O(SIZE / (BLOCKS * THREADS)) iterations per thread)
 *       and auxiliary space complexity is O(1).
 */
__global__ void add_vector(int *result, int *a, int *b) {
    int index = threadIdx.x + (blockIdx.x * blockDim.x);
    while (index < SIZE) {
        result[index] = a[index] + b[index];
        index += (blockDim.x * gridDim.x);
    }
}

/**
 * @brief Entry point of the grid-stride CUDA vector addition benchmark.
 *
 * Queries the active GPU's Streaming Multiprocessor count (`cudaDevAttrMultiProcessorCount`) to
 * size `BLOCKS` (`32 * numSMs`, clamped to at most `(SIZE + THREADS - 1) / THREADS`), allocates
 * three `SIZE`-element integer arrays on both host (`a`, `b`, `c`) and GPU device (`deviceA`,
 * `deviceB`, `deviceC`), initializes `a` and `b` via `fill_array()`, copies inputs from host to
 * device (`cudaMemcpyHostToDevice`), executes `N` timed, synchronized kernel launches of
 * `add_vector<<<BLOCKS, THREADS>>>` (where `N` is defined in `"utils.h"`), transfers the result
 * back to host (`cudaMemcpyDeviceToHost`), displays previews and average runtime in milliseconds,
 * and releases all host and device allocations.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    int *a, *b, *c;
    int *deviceA, *deviceB, *deviceC;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    int numSMs = 0;
    cudaDeviceGetAttribute(&numSMs, cudaDevAttrMultiProcessorCount, 0);

    const size_t maxBlocks = (SIZE + THREADS - 1) / THREADS;
    const size_t targetBlocks = (numSMs > 0) ? (32 * numSMs) : 32;
    const int BLOCKS = std::min<size_t>(maxBlocks, targetBlocks);

    a = new int [SIZE];
    b = new int [SIZE];
    c = new int [SIZE];

    cudaMalloc((void**) &deviceA, SIZE * sizeof(int));
    cudaMalloc((void**) &deviceB, SIZE * sizeof(int));
    cudaMalloc((void**) &deviceC, SIZE * sizeof(int));

    fill_array(a, SIZE);
    display_array("a:", a);
    fill_array(b, SIZE);
    display_array("b:", b);

    cudaMemcpy(deviceA, a, SIZE * sizeof(int), cudaMemcpyHostToDevice);
    cudaMemcpy(deviceB, b, SIZE * sizeof(int), cudaMemcpyHostToDevice);

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        start = std::chrono::steady_clock::now();

        add_vector<<<BLOCKS, THREADS>>>(deviceC, deviceA, deviceB);
        cudaDeviceSynchronize();

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }
    cudaMemcpy(c, deviceC, SIZE * sizeof(int), cudaMemcpyDeviceToHost);
    display_array("c:", c);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] a;
    delete [] b;
    delete [] c;

    cudaFree(deviceA);
    cudaFree(deviceB);
    cudaFree(deviceC);

    return 0;
}
/**
 * @file example05.cu
 * @author Pedro Perez
 * @brief Demonstrates parallel Monte Carlo estimation of $\pi$ on an NVIDIA GPU using CUDA and cuRAND.
 *
 * @details Allocates per-thread `curandState` PRNG states and per-block hit counters in GPU global
 *          memory, initializes independent pseudo-random sequences via `setup_random_generator()`,
 *          launches a CUDA `__global__` two-stage kernel (`aprox_pi()`, combining grid-stride
 *          2D unit-circle sampling with intra-block `__shared__` memory binary tree reduction)
 *          across `N` timed benchmark iterations, copies partial block counts back to host memory
 *          (`cudaMemcpyDeviceToHost`), computes $\pi \approx 4 \cdot \text{hits} / \text{points}$,
 *          and reports the estimate alongside average kernel runtime in milliseconds.
 *          Compilation command: `nvcc -std=c++11 -arch=sm_75 -o app example05.cu`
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
#include <curand_kernel.h>

/**
 * @brief Base grid resolution per axis (`1e4`), yielding `INTERVAL * INTERVAL = 1e8` total random sample points.
 */
const int INTERVAL = 10000; //1e4

/**
 * @brief Total number of 2D Monte Carlo sample points (`100,000,000`, stored as 64-bit `long long` to prevent 32-bit overflow).
 */
const long long NUMBER_OF_POINTS = static_cast<long long>(INTERVAL) * INTERVAL;

/**
 * @brief Number of threads per 1D CUDA thread block (`512`, a power of two required for tree reduction).
 */
const int THREADS = 512;

/**
 * @brief CUDA device kernel that counts random 2D points falling inside the unit circle ($x^2 + y^2 \le 1$) per block.
 *
 * Executes in two phases:
 * 1. **Grid-stride Monte Carlo sampling:** Each thread loads its grid-global PRNG state
 *    `states[globalTid]` into a register-resident `curandState` (`localState`) and iterates over
 *    sample indices separated by `blockDim.x * gridDim.x` starting at `globalTid` while
 *    `tid < NUMBER_OF_POINTS`. In each iteration, draws two uniform variates in `[-1, 1]` using
 *    `curand_uniform()`, tests whether $x^2 + y^2 \le 1$, increments its thread-local counter
 *    `local`, writes the updated PRNG state back to `states[globalTid]`, and stores `local` in
 *    `cache[threadIdx.x]`.
 * 2. **Intra-block binary tree reduction:** Synchronizes threads within the block (`__syncthreads()`)
 *    and halves the active stride `i` from `blockDim.x / 2` down to `1`, summing partial counts
 *    into `cache[0]`. Thread `0` writes the block hit count to `results[blockIdx.x]`.
 *
 * @param[in,out] states  Pointer to the per-thread `curandState` array in GPU global memory.
 * @param[out]    results Pointer to the `gridDim.x`-element output array in GPU global memory storing
 *                        each block's count of points inside the unit circle.
 *
 * @pre `states` must be initialized prior to launch via `setup_random_generator()`, `results` must
 *      point to a valid device allocation of at least `gridDim.x` elements, and `blockDim.x` must
 *      equal `THREADS` (a power of two).
 * @note Total sampling work across the grid is O(NUMBER_OF_POINTS) with O(log(THREADS)) parallel
 *       reduction depth per block and O(THREADS) static `__shared__` memory per block.
 */
__global__ void aprox_pi(curandState *states, int *results) {
    __shared__ int cache[THREADS];

    const int globalTid = threadIdx.x + (blockIdx.x * blockDim.x);
    long long tid = globalTid;
    const long long stride = static_cast<long long>(blockDim.x) * gridDim.x;
    const int cacheIndex = threadIdx.x;
    double x, y, dist;
    int local;

    curandState localState = states[globalTid];

    local = 0;
    while (tid < NUMBER_OF_POINTS) {
        x = (curand_uniform(&localState) * 2) - 1;
        y = (curand_uniform(&localState) * 2) - 1;
        dist = (x * x) + (y * y);
        if (dist <= 1) {
            local++;
        }
        
        tid += stride;
    }

    states[globalTid] = localState;
    cache[cacheIndex] = local;

    __syncthreads();

    int i = blockDim.x / 2;
    while (i > 0) {
        if (cacheIndex < i) {
            cache[cacheIndex] = cache[cacheIndex] + cache[cacheIndex + i];
        }
        __syncthreads();
        i /= 2;
    }

    if (cacheIndex == 0) {
        results[blockIdx.x] = cache[cacheIndex];
    }
}

/**
 * @brief CUDA device kernel that initializes an independent `curandState` PRNG sequence for each grid thread.
 *
 * Computes the global thread index `tid = threadIdx.x + blockIdx.x * blockDim.x` and invokes
 * `curand_init(tid, tid, 0, &state[tid])` so each thread in the `BLOCKS x THREADS` grid has a
 * distinct seed and subsequence with zero offset.
 *
 * @param[out] state Pointer to the `BLOCKS * THREADS`-element `curandState` array in GPU global memory.
 *
 * @pre `state` must point to a valid device allocation of at least `gridDim.x * blockDim.x` elements.
 * @note Time complexity is O(1) per thread (`O(BLOCKS * THREADS)` total across the grid).
 */
__global__ void setup_random_generator(curandState *state)
{
    int tid = threadIdx.x + blockIdx.x * blockDim.x;
    /* Each thread gets same seed, a different sequence
       number, no offset */
    curand_init(tid, tid, 0, &state[tid]);
}

/**
 * @brief Entry point of the CUDA Monte Carlo $\pi$ approximation benchmark.
 *
 * Queries the active GPU's Streaming Multiprocessor count (`cudaDevAttrMultiProcessorCount`) to
 * size `BLOCKS` (`32 * numSMs`, clamped to at most `(NUMBER_OF_POINTS + THREADS - 1) / THREADS`),
 * allocates host (`results`) and device (`deviceResults`, `deviceStates`) buffers, initializes
 * per-thread cuRAND states via `setup_random_generator<<<BLOCKS, THREADS>>>`, executes `N` timed,
 * synchronized launches of `aprox_pi<<<BLOCKS, THREADS>>>` (where `N` is defined in `"utils.h"`),
 * copies per-block hit counts back to host (`cudaMemcpyDeviceToHost`), sums the counts across all
 * blocks to compute $\pi \approx 4 \cdot \text{count} / \text{NUMBER\_OF\_POINTS}$, prints the
 * approximation (20 decimal places) and average kernel execution time in milliseconds, and
 * releases all device and host memory.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    int *results, *deviceResults, totalThreads;
    double count, result;
    curandState *deviceStates;
    
    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    int numSMs = 0;
    cudaDeviceGetAttribute(&numSMs, cudaDevAttrMultiProcessorCount, 0);

    const size_t maxBlocks = (NUMBER_OF_POINTS + THREADS - 1) / THREADS;
    const size_t targetBlocks = (numSMs > 0) ? (32 * numSMs) : 32;
    const int BLOCKS = std::min<size_t>(maxBlocks, targetBlocks);

    results = new int[BLOCKS];

    totalThreads = THREADS * BLOCKS;
    cudaMalloc( (void**) &deviceResults, BLOCKS * sizeof(int) );
    cudaMalloc( (void**) &deviceStates, totalThreads * sizeof(curandState) );

    setup_random_generator<<<BLOCKS, THREADS>>> (deviceStates);

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        start = std::chrono::steady_clock::now();

        aprox_pi<<<BLOCKS, THREADS>>> (deviceStates, deviceResults);
        cudaDeviceSynchronize();

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }

    cudaMemcpy(results, deviceResults, BLOCKS * sizeof(int), cudaMemcpyDeviceToHost);

    count = 0;
    for (int i = 0; i < BLOCKS; i++) {
        count += results[i];
    }

    result = ((double) (4.0 * count)) / ((double) NUMBER_OF_POINTS);
    std::cout << "result = " << std::fixed << std::setprecision(20) 
              << result << "\n";
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    cudaFree(deviceResults);
    cudaFree(deviceStates);

    delete [] results;

    return 0;
}
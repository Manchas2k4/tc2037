/**
 * @file example04.cu
 * @author Pedro Perez
 * @brief Demonstrates parallel minimum-value reduction across an integer array on an NVIDIA GPU using CUDA.
 *
 * @details Allocates host and device integer buffers, transfers input data to GPU global memory
 *          (`cudaMemcpyHostToDevice`), launches a CUDA `__global__` two-stage reduction kernel
 *          (grid-stride local reduction followed by intra-block `__shared__` memory binary tree
 *          reduction) across `N` timed benchmark iterations, copies per-block partial minima back
 *          to host memory (`cudaMemcpyDeviceToHost`), completes the final reduction on the CPU,
 *          and reports the average kernel runtime in milliseconds.
 *          Compilation command: `nvcc -std=c++11 -arch=sm_75 -o app example04.cu`
 *
 * @copyright Copyright (c) 2026 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <iomanip>
#include <chrono>
#include <algorithm>
#include <climits>
#include <cstddef>
#include "utils.h"
#include <cuda_runtime.h>

/**
 * @brief Number of elements in the input integer array (`1e8`, ~400 MB).
 */
const int SIZE = 100000000; //1e8

/**
 * @brief Number of threads per 1D CUDA thread block (`512`, a power of two required for tree reduction).
 */
const int THREADS = 512;

/**
 * @brief CUDA device helper function that returns the smaller of two integers.
 *
 * @param[in] a First integer operand.
 * @param[in] b Second integer operand.
 * @return int The minimum value between `a` and `b`.
 */
__device__ int minimum(int a, int b) {
    if (a < b) {
        return a;
    } else {
        return b;
    }
}

/**
 * @brief CUDA device kernel that computes the minimum value of `array` per thread block using `__shared__` memory.
 *
 * Executes in two phases:
 * 1. **Grid-stride local reduction:** Initializes each thread's local minimum `aux` to `INT_MAX`,
 *    scans elements separated by `blockDim.x * gridDim.x` starting at `threadIdx.x + blockIdx.x * blockDim.x`
 *    while `index < SIZE`, and writes the local minimum to shared memory `cache[threadIdx.x]`.
 * 2. **Intra-block binary tree reduction:** Synchronizes all threads in the block (`__syncthreads()`)
 *    and halves the active thread stride `i` from `blockDim.x / 2` down to `1`, accumulating
 *    pairwise minima into `cache[0]`. Thread `0` writes the block minimum to `results[blockIdx.x]`.
 *
 * @param[in]  array   Pointer to the `SIZE`-element input integer array in GPU global memory.
 * @param[out] results Pointer to the `gridDim.x`-element output array in GPU global memory storing
 *                     each block's partial minimum.
 *
 * @pre `array` must point to a valid device allocation of at least `SIZE` elements, `results` to at
 *      least `gridDim.x` elements, and `blockDim.x` must equal `THREADS` (a power of two).
 * @note Total work across the grid is O(SIZE) with O(log(THREADS)) parallel reduction depth per
 *       block and O(THREADS) static `__shared__` memory per block.
 */
__global__ void minimum(int *array, int *results) {
    __shared__ int cache[THREADS];

    int index = threadIdx.x + (blockIdx.x * blockDim.x);
    int cacheIndex = threadIdx.x;

    int aux = INT_MAX;
    while (index < SIZE) {
        aux = minimum(aux, array[index]);        
        index += blockDim.x * gridDim.x;
    }

    cache[cacheIndex] = aux;

    __syncthreads();

    int i = blockDim.x / 2;
    while (i > 0) {
        if (cacheIndex < i) {
            cache[cacheIndex] = minimum(cache[cacheIndex], cache[cacheIndex + i]);
        }
        __syncthreads();
        i /= 2;
    }

    if (cacheIndex == 0) {
        results[blockIdx.x] = cache[cacheIndex];
    }
}

/**
 * @brief Entry point of the parallel CUDA minimum-reduction benchmark.
 *
 * Queries the active GPU's Streaming Multiprocessor count (`cudaDevAttrMultiProcessorCount`) to
 * size `BLOCKS` (`32 * numSMs`, clamped to at most `(SIZE + THREADS - 1) / THREADS`), allocates host
 * (`array`, `results`) and device (`deviceArray`, `deviceResults`) buffers, fills `array` with random integers
 * via `random_array()`, copies `array` to `deviceArray` (`cudaMemcpyHostToDevice`), executes `N` timed,
 * synchronized launches of `minimum<<<BLOCKS, THREADS>>>` (where `N` is defined in `"utils.h"`),
 * copies the `BLOCKS` partial block minima back to `results` (`cudaMemcpyDeviceToHost`), finishes
 * the final reduction on the host CPU using `INT_MAX` and `std::min`, prints the global minimum and
 * average kernel execution time in milliseconds, and frees all device and host allocations.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    int i, *array, *results;
    int *deviceArray, *deviceResults;
    
    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    int numSMs = 0;
    cudaDeviceGetAttribute(&numSMs, cudaDevAttrMultiProcessorCount, 0);

    const size_t maxBlocks = (SIZE + THREADS - 1) / THREADS;
    const size_t targetBlocks = (numSMs > 0) ? (32 * numSMs) : 32;
    const int BLOCKS = std::min<size_t>(maxBlocks, targetBlocks);

    array =  new int[SIZE];
    random_array(array, SIZE);
    display_array("array", array);

    results = new int[BLOCKS];

    cudaMalloc( (void**) &deviceArray, SIZE * sizeof(int) );
    cudaMalloc( (void**) &deviceResults, BLOCKS * sizeof(int) );

    cudaMemcpy(deviceArray, array, SIZE * sizeof(int), cudaMemcpyHostToDevice);

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        start = std::chrono::steady_clock::now();

        minimum<<<BLOCKS, THREADS>>> (deviceArray, deviceResults);
        cudaDeviceSynchronize();

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }

    cudaMemcpy(results, deviceResults, BLOCKS * sizeof(int), cudaMemcpyDeviceToHost);

    int aux = INT_MAX;
    for (i = 0; i < BLOCKS; i++) {
        aux = std::min(aux, results[i]);
    }

    std::cout << "result = " << aux << "\n";
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    cudaFree(deviceArray);
    cudaFree(deviceResults);

    delete [] array;
    delete [] results;

    return 0;
}
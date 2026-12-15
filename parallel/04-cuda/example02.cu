/**
 * @file example02.cu
 * @author Pedro Perez
 * @brief Demonstrates parallel element search-and-replace (`dest[i] = (source[i] == X) ? Y : source[i]`) on an NVIDIA GPU using CUDA.
 *
 * @details Allocates host and device integer buffers of size $N$, transfers the input array to
 *          GPU global memory (`cudaMemcpyHostToDevice`), launches a CUDA `__global__` grid-stride
 *          replacement kernel across `N` timed benchmark iterations, copies the modified array
 *          back to host memory (`cudaMemcpyDeviceToHost`), and reports the average kernel
 *          runtime in milliseconds.
 *          Compilation command: `nvcc -std=c++11 -arch=sm_75 -o app example02.cu`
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
 * @brief Number of elements in each host and device integer array (`1e8`, stored as `std::size_t` to prevent 32-bit overflow in byte-size calculations).
 */
const std::size_t SIZE = 100000000ULL; // 1e8

/**
 * @brief Number of threads per 1D CUDA thread block (`512`, equivalent to 16 warps per block).
 */
const int THREADS = 512;

/**
 * @brief CUDA device kernel that replaces all occurrences of `oldElement` with `newElement` via a grid-stride loop.
 *
 * Computes each thread's initial global index `index = threadIdx.x + blockIdx.x * blockDim.x`
 * and advances by the grid stride `blockDim.x * gridDim.x` until `index >= SIZE`, writing
 * `newElement` wherever `source[index] == oldElement` and copying `source[index]` unchanged
 * otherwise.
 *
 * @param[in]  source     Pointer to the input integer array in GPU global memory.
 * @param[out] dest       Pointer to the output integer array in GPU global memory.
 * @param[in]  oldElement Target integer value to be replaced (passed by value in kernel arguments).
 * @param[in]  newElement Replacement integer value (passed by value in kernel arguments).
 *
 * @pre `source` and `dest` must point to valid device allocations of at least `SIZE` elements.
 * @note Total work across the grid is O(SIZE) (O(SIZE / (BLOCKS * THREADS)) iterations per thread)
 *       and auxiliary space complexity is O(1).
 * @warning Inside `replace()`, `index` is declared as 32-bit `int` while `SIZE` is `std::size_t`
 *          (64-bit); if `SIZE` exceeds `INT_MAX` (`2,147,483,647`), `index` will overflow.
 */
__global__ void replace(int *source, int *dest,  int oldElement, int newElement) {
    int index = threadIdx.x + (blockIdx.x * blockDim.x);

    while (index < SIZE) {
        dest[index] = (source[index] == oldElement)? newElement : source[index];
        index += (blockDim.x * gridDim.x);
    }
}

/**
 * @brief Entry point of the parallel CUDA element-replacement benchmark.
 *
 * Allocates `SIZE`-element host buffers (`array`, `aux`) and GPU device buffers (`deviceArray`,
 * `deviceAux`), initializes `array` to `1`s, queries the active GPU's Streaming Multiprocessor
 * count (`cudaDevAttrMultiProcessorCount`) to size `BLOCKS`, copies `array` to `deviceArray`,
 * executes `N` timed, synchronized kernel launches of `replace<<<BLOCKS, THREADS>>>` passing
 * `oldElement` and `newElement` by value (where `N` is defined in `"utils.h"`), transfers
 * `deviceAux` back to `aux`, displays previews and average execution time in milliseconds,
 * and frees all host and device resources.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    int *array, *aux;
    int *deviceArray, *deviceAux;
    int oldElement, newElement;

    // These variables are used to keep track of the execution time.
    std::chrono::steady_clock::time_point start, end;
    double timeElapsed;

    int numSMs = 0;
    cudaDeviceGetAttribute(&numSMs, cudaDevAttrMultiProcessorCount, 0);

    const size_t maxBlocks = (SIZE + THREADS - 1) / THREADS;
    const size_t targetBlocks = (numSMs > 0) ? (32 * numSMs) : 32;
    const int BLOCKS = std::min<size_t>(maxBlocks, targetBlocks);

    array = new int[SIZE];
    for (int i = 0; i < SIZE; i++) {
        array[i] = 1;
    }
    display_array("before", array);
    
    aux = new int[SIZE];

    oldElement = 1;
    newElement = -1;

    cudaMalloc((void**) &deviceArray, SIZE * sizeof(int));
    cudaMalloc((void**) &deviceAux, SIZE * sizeof(int));
    
    cudaMemcpy(deviceArray, array, SIZE * sizeof(int), 
            cudaMemcpyHostToDevice);

    std::cout << "Starting...\n";
    timeElapsed = 0;
    for (int j = 0; j < N; j++) {
        start = std::chrono::steady_clock::now();

        replace<<<BLOCKS, THREADS>>>(deviceArray, deviceAux, 
            oldElement, newElement);
        cudaDeviceSynchronize();

        end = std::chrono::steady_clock::now();
        timeElapsed += std::chrono::duration<double, std::milli>(end - start).count();
    }
    
    cudaMemcpy(aux, deviceAux, SIZE * sizeof(int), cudaMemcpyDeviceToHost);
    display_array("after", aux);
    std::cout << "avg time = " << std::fixed << std::setprecision(3) 
              << (timeElapsed / N) <<  " ms\n";

    delete [] array;
    delete [] aux;

    cudaFree(deviceArray);
    cudaFree(deviceAux);

    return 0;
}
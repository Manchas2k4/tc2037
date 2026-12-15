/**
 * @file intro01.cu
 * @author Pedro Perez
 * @brief Demonstrates fundamental CUDA C++ directives and the basic Host–Device memory and kernel execution lifecycle (`add<<<1, 1>>>`).
 *
 * @details Allocates scalar integer buffers in GPU global memory (`cudaMalloc`), transfers input
 *          values from host to device (`cudaMemcpyHostToDevice`), executes a single-thread
 *          `__global__` addition kernel (`add<<<1, 1>>>`), copies the result back to host memory
 *          (`cudaMemcpyDeviceToHost`), displays the computed sum, and frees device allocations
 *          (`cudaFree`).
 *          Compilation command: `nvcc -std=c++11 -arch=sm_75 -o app intro01.cu`
 *
 * @copyright Copyright (c) 2023 by Tecnologico de Monterrey.
 *            All Rights Reserved. May be reproduced for any non-commercial purpose.
 */

#include <iostream>
#include <cuda_runtime.h>

/**
 * @brief CUDA device kernel that adds two scalar integers in GPU global memory.
 *
 * Executed by a single GPU thread (`<<<1, 1>>>`), dereferencing input device pointers `a` and `b`
 * and writing their sum into the output location pointed to by `c`.
 *
 * @param[in]  a Pointer to the first integer operand in GPU global memory.
 * @param[in]  b Pointer to the second integer operand in GPU global memory.
 * @param[out] c Pointer to the output integer in GPU global memory receiving `*a + *b`.
 *
 * @pre `a`, `b`, and `c` must point to valid, non-null device allocations of at least `sizeof(int)` bytes.
 * @note Time and auxiliary device space complexity are O(1).
 */
__global__ void add(int *a, int *b, int *c) {
    *c = *a + *b;
}

/**
 * @brief Entry point demonstrating the standard CUDA Host–Device memory and execution lifecycle.
 *
 * Initializes host scalars `a = 12` and `b = 13`, allocates single-integer device buffers
 * (`deviceA`, `deviceB`, `deviceC`) via `cudaMalloc()`, copies inputs from host to device
 * (`cudaMemcpyHostToDevice`), launches `add<<<1, 1>>>` on the default CUDA stream, copies the
 * result back to host variable `c` (`cudaMemcpyDeviceToHost`, which implicitly synchronizes the
 * default stream), prints `c = 25`, and releases all device allocations via `cudaFree()`.
 *
 * @param argc Number of command-line arguments (unused).
 * @param argv Array of command-line argument strings (unused).
 * @return int Returns 0 upon successful completion.
 */
int main(int argc, char* argv[]) {
    int a, b, c;
    int *deviceA, *deviceB, *deviceC;
    
    a = 12;
    b = 13;

    cudaMalloc((void**) &deviceA, sizeof(int));
    cudaMalloc((void**) &deviceB, sizeof(int));
    cudaMalloc((void**) &deviceC, sizeof(int));

    cudaMemcpy(deviceA, &a, sizeof(int), cudaMemcpyHostToDevice);
    cudaMemcpy(deviceB, &b, sizeof(int), cudaMemcpyHostToDevice);

    add<<<1, 1>>>(deviceA, deviceB, deviceC);

    cudaMemcpy(&c, deviceC, sizeof(int), cudaMemcpyDeviceToHost);

    std::cout << "c = " << c << "\n";

    cudaFree(deviceA);
    cudaFree(deviceB);
    cudaFree(deviceC);

    return 0;
}

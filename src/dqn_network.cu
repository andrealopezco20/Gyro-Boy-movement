#include "dqn_network.hpp"
#include <cuda_runtime.h>
#include <curand.h>
#include <curand_kernel.h>
#include <cmath>
#include <random>
#include <algorithm>
#include <fstream>
#include <iostream>

#define CUDA_CHECK(call) \
    do { \
        cudaError_t error = call; \
        if (error != cudaSuccess) { \
            fprintf(stderr, "CUDA error at %s:%d: %s\n", __FILE__, __LINE__, cudaGetErrorString(error)); \
            exit(EXIT_FAILURE); \
        } \
    } while(0)

namespace dqn {

// Kernel CUDA para ReLU
__global__ void reluKernel(float* data, int size) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < size) {
        data[idx] = fmaxf(0.0f, data[idx]);
    }
}

// Kernel CUDA para multiplicación matriz-vector + bias
__global__ void matmulAddBiasKernel(const float* W, const float* x, const float* b, float* y, int m, int n) {
    int row = blockIdx.x * blockDim.x + threadIdx.x;
    if (row < m) {
        float sum = 0.0f;
        for (int col = 0; col < n; col++) {
            sum += W[row * n + col] * x[col];
        }
        y[row] = sum + b[row];
    }
}

DQNetwork::DQNetwork(int input_size, int hidden1_size, int hidden2_size, int output_size)
    : input_size(input_size), hidden1_size(hidden1_size), 
      hidden2_size(hidden2_size), output_size(output_size),
      learning_rate(0.001f) {
    
    allocateMemory();
    initializeWeights();
}

DQNetwork::~DQNetwork() {
    freeMemory();
}

void DQNetwork::allocateMemory() {
    // Pesos
    CUDA_CHECK(cudaMalloc(&d_W1, hidden1_size * input_size * sizeof(float)));
    CUDA_CHECK(cudaMalloc(&d_b1, hidden1_size * sizeof(float)));
    
    CUDA_CHECK(cudaMalloc(&d_W2, hidden2_size * hidden1_size * sizeof(float)));
    CUDA_CHECK(cudaMalloc(&d_b2, hidden2_size * sizeof(float)));
    
    CUDA_CHECK(cudaMalloc(&d_W3, output_size * hidden2_size * sizeof(float)));
    CUDA_CHECK(cudaMalloc(&d_b3, output_size * sizeof(float)));
    
    // Activaciones
    CUDA_CHECK(cudaMalloc(&d_h1, hidden1_size * sizeof(float)));
    CUDA_CHECK(cudaMalloc(&d_h2, hidden2_size * sizeof(float)));
    CUDA_CHECK(cudaMalloc(&d_output, output_size * sizeof(float)));
}

void DQNetwork::freeMemory() {
    cudaFree(d_W1); cudaFree(d_b1);
    cudaFree(d_W2); cudaFree(d_b2);
    cudaFree(d_W3); cudaFree(d_b3);
    cudaFree(d_h1); cudaFree(d_h2); cudaFree(d_output);
}

void DQNetwork::initializeWeights() {
    std::random_device rd;
    std::mt19937 gen(rd());
    
    // Xavier initialization
    auto initLayer = [&](float* d_W, float* d_b, int rows, int cols) {
        float scale = std::sqrt(2.0f / (rows + cols));
        std::normal_distribution<float> dist(0.0f, scale);
        
        std::vector<float> W(rows * cols);
        std::vector<float> b(rows, 0.0f);
        
        for (auto& w : W) w = dist(gen);
        
        CUDA_CHECK(cudaMemcpy(d_W, W.data(), rows * cols * sizeof(float), cudaMemcpyHostToDevice));
        CUDA_CHECK(cudaMemcpy(d_b, b.data(), rows * sizeof(float), cudaMemcpyHostToDevice));
    };
    
    initLayer(d_W1, d_b1, hidden1_size, input_size);
    initLayer(d_W2, d_b2, hidden2_size, hidden1_size);
    initLayer(d_W3, d_b3, output_size, hidden2_size);
}

std::vector<float> DQNetwork::forward(const std::vector<float>& state) {
    // Copiar estado a GPU
    float* d_input;
    CUDA_CHECK(cudaMalloc(&d_input, input_size * sizeof(float)));
    CUDA_CHECK(cudaMemcpy(d_input, state.data(), input_size * sizeof(float), cudaMemcpyHostToDevice));
    
    int blockSize = 256;
    
    // Capa 1: h1 = ReLU(W1 * input + b1)
    int gridSize1 = (hidden1_size + blockSize - 1) / blockSize;
    matmulAddBiasKernel<<<gridSize1, blockSize>>>(d_W1, d_input, d_b1, d_h1, hidden1_size, input_size);
    reluKernel<<<gridSize1, blockSize>>>(d_h1, hidden1_size);
    
    // Capa 2: h2 = ReLU(W2 * h1 + b2)
    int gridSize2 = (hidden2_size + blockSize - 1) / blockSize;
    matmulAddBiasKernel<<<gridSize2, blockSize>>>(d_W2, d_h1, d_b2, d_h2, hidden2_size, hidden1_size);
    reluKernel<<<gridSize2, blockSize>>>(d_h2, hidden2_size);
    
    // Capa 3: output = W3 * h2 + b3
    int gridSize3 = (output_size + blockSize - 1) / blockSize;
    matmulAddBiasKernel<<<gridSize3, blockSize>>>(d_W3, d_h2, d_b3, d_output, output_size, hidden2_size);
    
    CUDA_CHECK(cudaDeviceSynchronize());
    
    // Copiar resultado de vuelta a CPU
    std::vector<float> q_values(output_size);
    CUDA_CHECK(cudaMemcpy(q_values.data(), d_output, output_size * sizeof(float), cudaMemcpyDeviceToHost));
    
    cudaFree(d_input);
    
    return q_values;
}

int DQNetwork::selectAction(const std::vector<float>& state, float epsilon) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    
    if (dist(gen) < epsilon) {
        // Acción aleatoria (exploración)
        std::uniform_int_distribution<int> action_dist(0, output_size - 1);
        return action_dist(gen);
    } else {
        // Acción greedy (explotación)
        return selectGreedyAction(state);
    }
}

int DQNetwork::selectGreedyAction(const std::vector<float>& state) {
    auto q_values = forward(state);
    return std::max_element(q_values.begin(), q_values.end()) - q_values.begin();
}

void DQNetwork::train(const std::vector<float>& state, 
                      int action,
                      float reward,
                      const std::vector<float>& next_state,
                      bool terminal,
                      float gamma) {
    // Forward pass para estado actual
    auto q_values = forward(state);
    
    // Target Q-value
    float target;
    if (terminal) {
        target = reward;
    } else {
        auto next_q_values = forward(next_state);
        float max_next_q = *std::max_element(next_q_values.begin(), next_q_values.end());
        target = reward + gamma * max_next_q;
    }
    
    // Calcular error
    float td_error = target - q_values[action];
    
    // TODO: Implementar backpropagation con CUDA
    // Por ahora, una versión simplificada
    
    std::cout << "Training: action=" << action << " reward=" << reward 
              << " q=" << q_values[action] << " target=" << target 
              << " error=" << td_error << std::endl;
}

void DQNetwork::copyWeightsFrom(const DQNetwork& other) {
    CUDA_CHECK(cudaMemcpy(d_W1, other.d_W1, hidden1_size * input_size * sizeof(float), cudaMemcpyDeviceToDevice));
    CUDA_CHECK(cudaMemcpy(d_b1, other.d_b1, hidden1_size * sizeof(float), cudaMemcpyDeviceToDevice));
    
    CUDA_CHECK(cudaMemcpy(d_W2, other.d_W2, hidden2_size * hidden1_size * sizeof(float), cudaMemcpyDeviceToDevice));
    CUDA_CHECK(cudaMemcpy(d_b2, other.d_b2, hidden2_size * sizeof(float), cudaMemcpyDeviceToDevice));
    
    CUDA_CHECK(cudaMemcpy(d_W3, other.d_W3, output_size * hidden2_size * sizeof(float), cudaMemcpyDeviceToDevice));
    CUDA_CHECK(cudaMemcpy(d_b3, other.d_b3, output_size * sizeof(float), cudaMemcpyDeviceToDevice));
}

void DQNetwork::saveWeights(const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);
    
    auto saveLayer = [&](float* d_W, float* d_b, int rows, int cols) {
        std::vector<float> W(rows * cols);
        std::vector<float> b(rows);
        
        CUDA_CHECK(cudaMemcpy(W.data(), d_W, rows * cols * sizeof(float), cudaMemcpyDeviceToHost));
        CUDA_CHECK(cudaMemcpy(b.data(), d_b, rows * sizeof(float), cudaMemcpyDeviceToHost));
        
        file.write((char*)W.data(), rows * cols * sizeof(float));
        file.write((char*)b.data(), rows * sizeof(float));
    };
    
    saveLayer(d_W1, d_b1, hidden1_size, input_size);
    saveLayer(d_W2, d_b2, hidden2_size, hidden1_size);
    saveLayer(d_W3, d_b3, output_size, hidden2_size);
    
    file.close();
    std::cout << "Weights saved to " << filename << std::endl;
}

void DQNetwork::loadWeights(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    
    if (!file.is_open()) {
        std::cerr << "Failed to open " << filename << std::endl;
        return;
    }
    
    auto loadLayer = [&](float* d_W, float* d_b, int rows, int cols) {
        std::vector<float> W(rows * cols);
        std::vector<float> b(rows);
        
        file.read((char*)W.data(), rows * cols * sizeof(float));
        file.read((char*)b.data(), rows * sizeof(float));
        
        CUDA_CHECK(cudaMemcpy(d_W, W.data(), rows * cols * sizeof(float), cudaMemcpyHostToDevice));
        CUDA_CHECK(cudaMemcpy(d_b, b.data(), rows * sizeof(float), cudaMemcpyHostToDevice));
    };
    
    loadLayer(d_W1, d_b1, hidden1_size, input_size);
    loadLayer(d_W2, d_b2, hidden2_size, hidden1_size);
    loadLayer(d_W3, d_b3, output_size, hidden2_size);
    
    file.close();
    std::cout << "Weights loaded from " << filename << std::endl;
}

} // namespace dqn

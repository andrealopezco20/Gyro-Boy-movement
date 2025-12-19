#pragma once

#include <vector>
#include <memory>
#include <cuda_runtime.h>

namespace dqn {

class DQNetwork {
private:
    int input_size;
    int hidden1_size;
    int hidden2_size;
    int output_size;
    
    // Pesos y biases en GPU
    float *d_W1, *d_b1;  // Primera capa
    float *d_W2, *d_b2;  // Segunda capa  
    float *d_W3, *d_b3;  // Capa de salida
    
    // Buffers de activaciones en GPU
    float *d_h1, *d_h2, *d_output;
    
    // Para entrenamiento
    float learning_rate;
    
    void allocateMemory();
    void freeMemory();
    void initializeWeights();
    
public:
    DQNetwork(int input_size, int hidden1_size, int hidden2_size, int output_size);
    ~DQNetwork();
    
    // Forward pass
    std::vector<float> forward(const std::vector<float>& state);
    
    // Selección de acción
    int selectAction(const std::vector<float>& state, float epsilon);
    int selectGreedyAction(const std::vector<float>& state);
    
    // Entrenamiento
    void train(const std::vector<float>& state, 
               int action,
               float reward,
               const std::vector<float>& next_state,
               bool terminal,
               float gamma);
    
    // Copiar pesos de otra red (para target network)
    void copyWeightsFrom(const DQNetwork& other);
    
    // Guardar/Cargar modelo
    void saveWeights(const std::string& filename);
    void loadWeights(const std::string& filename);
    
    // Setters
    void setLearningRate(float lr) { learning_rate = lr; }
};

} // namespace dqn

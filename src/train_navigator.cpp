#include "navigation_environment.hpp"
#include "dqn_network.hpp"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <chrono>

using namespace navigation;
using namespace dqn;

struct TrainingConfig {
    std::string ev3_host = "169.254.168.5";
    int num_episodes = 10;
    int max_steps_per_episode = 200;
    
    // Hiperparámetros DQN
    float gamma = 0.99f;
    float epsilon_start = 1.0f;
    float epsilon_end = 0.05f;
    float epsilon_decay = 0.995f;
    float learning_rate = 0.001f;
    
    // Red neuronal
    int hidden1_size = 64;
    int hidden2_size = 32;
    
    // Guardado
    std::string model_save_path = "navigator_dqn_model.bin";
    int save_every_n_episodes = 25;
};

void printProgress(int episode, int total_episodes, float avg_reward, float epsilon, float avg_distance) {
    std::cout << "\n========================================" << std::endl;
    std::cout << "Episode: " << episode << "/" << total_episodes << std::endl;
    std::cout << "Avg Reward: " << std::fixed << std::setprecision(2) << avg_reward << std::endl;
    std::cout << "Avg Distance: " << std::fixed << std::setprecision(1) << avg_distance << " mm" << std::endl;
    std::cout << "Epsilon: " << std::fixed << std::setprecision(4) << epsilon << std::endl;
    std::cout << "========================================" << std::endl;
}

int main(int argc, char** argv) {
    TrainingConfig config;
    
    if (argc > 1) {
        config.ev3_host = argv[1];
    }
    
    std::cout << "╔════════════════════════════════════════════╗" << std::endl;
    std::cout << "║   AUTONOMOUS NAVIGATOR DQN TRAINING        ║" << std::endl;
    std::cout << "╚════════════════════════════════════════════╝" << std::endl;
    std::cout << "\nConfiguration:" << std::endl;
    std::cout << "  EV3 Host: " << config.ev3_host << std::endl;
    std::cout << "  Episodes: " << config.num_episodes << std::endl;
    std::cout << "  Max Steps: " << config.max_steps_per_episode << std::endl;
    std::cout << "  Learning Rate: " << config.learning_rate << std::endl;
    std::cout << std::endl;
    
    try {
        // Crear entorno
        std::cout << "Initializing Navigation Environment..." << std::endl;
        NavigationEnvironment env(config.ev3_host);
        env.setMaxStepsPerEpisode(config.max_steps_per_episode);
        
        // Crear redes DQN
        std::cout << "\nInitializing DQN networks..." << std::endl;
        int state_dim = State::getDimension();
        int num_actions = Action::getNumActions();
        
        std::cout << "State dimension: " << state_dim << std::endl;
        std::cout << "Number of actions: " << num_actions << std::endl;
        
        DQNetwork policy_net(state_dim, config.hidden1_size, config.hidden2_size, num_actions);
        DQNetwork target_net(state_dim, config.hidden1_size, config.hidden2_size, num_actions);
        
        policy_net.setLearningRate(config.learning_rate);
        target_net.copyWeightsFrom(policy_net);
        
        // Variables de entrenamiento
        float epsilon = config.epsilon_start;
        std::vector<float> episode_rewards;
        std::vector<float> episode_distances;
        
        // Archivo de log
        std::ofstream log_file("training_log.csv");
        log_file << "episode,steps,total_reward,avg_reward,avg_distance,epsilon,collisions\n";
        
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "Starting training..." << std::endl;
        std::cout << "Actions: FORWARD, TURN_LEFT, TURN_RIGHT, BACKWARD, STOP" << std::endl;
        std::cout << std::string(50, '=') << "\n" << std::endl;
        
        auto training_start = std::chrono::high_resolution_clock::now();
        
        // Loop de entrenamiento
        for (int episode = 0; episode < config.num_episodes; episode++) {
            auto episode_start = std::chrono::high_resolution_clock::now();
            
            // Reset entorno
            State state = env.reset();
            float total_reward = 0.0f;
            float avg_distance = 0.0f;
            int steps = 0;
            
            std::cout << "\n--- Episode " << (episode + 1) << " ---" << std::endl;
            
            // Loop del episodio
            while (!env.isTerminal() && steps < config.max_steps_per_episode) {
                // Seleccionar acción
                std::vector<float> state_vec = state.toVector();
                int action_idx = policy_net.selectAction(state_vec, epsilon);
                Action action = Action::fromIndex(action_idx);
                
                // Ejecutar acción
                auto [next_state, reward] = env.step(action);
                total_reward += reward;
                avg_distance += next_state.distance_front;
                steps++;
                
                // Entrenar red
                std::vector<float> next_state_vec = next_state.toVector();
                policy_net.train(state_vec, action_idx, reward, next_state_vec, 
                               env.isTerminal(), config.gamma);
                
                state = next_state;
                
                // Mostrar progreso cada 20 pasos
                if (steps % 20 == 0) {
                    std::cout << "  Step " << steps 
                             << ": distance=" << state.distance_front << "mm"
                             << ", action=" << action.name
                             << ", reward=" << std::fixed << std::setprecision(1) << reward 
                             << std::endl;
                }
            }
            
            avg_distance /= steps;
            
            // Actualizar epsilon (decay)
            epsilon = std::max(config.epsilon_end, epsilon * config.epsilon_decay);
            
            // Actualizar target network cada 5 episodios
            if ((episode + 1) % 5 == 0) {
                target_net.copyWeightsFrom(policy_net);
                std::cout << "  → Target network updated" << std::endl;
            }
            
            // Guardar estadísticas
            episode_rewards.push_back(total_reward);
            episode_distances.push_back(avg_distance);
            
            // Calcular promedios
            int window = std::min(10, (int)episode_rewards.size());
            float avg_reward = 0.0f;
            float avg_dist_window = 0.0f;
            
            for (size_t i = episode_rewards.size() - window; i < episode_rewards.size(); i++) {
                avg_reward += episode_rewards[i];
                avg_dist_window += episode_distances[i];
            }
            avg_reward /= window;
            avg_dist_window /= window;
            
            auto episode_end = std::chrono::high_resolution_clock::now();
            auto episode_duration = std::chrono::duration_cast<std::chrono::seconds>(
                episode_end - episode_start).count();
            
            std::cout << "  Episode completed: " << steps << " steps, "
                     << "reward=" << std::fixed << std::setprecision(1) << total_reward << ", "
                     << "avg_dist=" << avg_distance << "mm, "
                     << "time=" << episode_duration << "s" << std::endl;
            
            // Log
            log_file << (episode + 1) << "," << steps << "," << total_reward << "," 
                    << avg_reward << "," << avg_distance << "," << epsilon << ",0\n";
            log_file.flush();
            
            // Mostrar progreso
            if ((episode + 1) % 5 == 0) {
                printProgress(episode + 1, config.num_episodes, avg_reward, epsilon, avg_dist_window);
            }
            
            // Guardar modelo
            if ((episode + 1) % config.save_every_n_episodes == 0) {
                policy_net.saveWeights(config.model_save_path);
            }
        }
        
        auto training_end = std::chrono::high_resolution_clock::now();
        auto training_duration = std::chrono::duration_cast<std::chrono::minutes>(
            training_end - training_start).count();
        
        // Guardar modelo final
        policy_net.saveWeights(config.model_save_path);
        log_file.close();
        
        // Estadísticas finales
        env.printStats();
        
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "Training completed!" << std::endl;
        std::cout << "Total time: " << training_duration << " minutes" << std::endl;
        std::cout << "Model saved to: " << config.model_save_path << std::endl;
        std::cout << std::string(50, '=') << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}

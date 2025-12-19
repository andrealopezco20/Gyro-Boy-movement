cmake_minimum_required(VERSION 3.10)
project(GyroBoySelfBalance LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 14)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

# Flags de compilación
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -Wall")
set(CMAKE_CUDA_FLAGS "${CMAKE_CUDA_FLAGS} -O3")

# Buscar CUDA
find_package(CUDA REQUIRED)
include_directories(${CUDA_INCLUDE_DIRS})
include_directories(${CMAKE_SOURCE_DIR}/src)

# ============================================
# Tests básicos (sin CUDA)
# ============================================

# Test de detección de puertos
add_executable(test_ev3_ports test_ev3_ports.cpp)
target_link_libraries(test_ev3_ports stdc++fs)

# Test de motores
add_executable(test_motors test_motors.cpp)
target_link_libraries(test_motors stdc++fs pthread)

# Test de giroscopio
add_executable(test_gyro test_gyro.cpp)
target_link_libraries(test_gyro stdc++fs pthread)

# Test individual de dispositivos
add_executable(test_individual_devices test_individual_devices.cpp)
target_link_libraries(test_individual_devices stdc++fs pthread)

# Verificación de sensores para navegación
add_executable(verify_sensors verify_sensors.cpp)
target_link_libraries(verify_sensors ev3_interface)

# Test de movimiento de ruedas
add_executable(test_wheel_movement test_wheel_movement.cpp)
target_link_libraries(test_wheel_movement ev3_interface)

# ============================================
# DQN Training con CUDA
# ============================================

# Biblioteca de interfaz EV3
add_library(ev3_interface STATIC
    src/ev3_interface.cpp
    src/gyro_environment.cpp
    src/navigation_environment.cpp
)
target_link_libraries(ev3_interface pthread)

# Red neuronal DQN con CUDA
add_library(dqn_network STATIC
    src/dqn_network.cu
)
set_target_properties(dqn_network PROPERTIES
    CUDA_SEPARABLE_COMPILATION ON
)
target_link_libraries(dqn_network ${CUDA_LIBRARIES} ${CUDA_curand_LIBRARY})

# Programa principal de entrenamiento - Gyro Boy
add_executable(train_gyroboy
    src/train_gyroboy.cpp
)
target_link_libraries(train_gyroboy
    ev3_interface
    dqn_network
    pthread
)

# Programa de navegador autónomo
add_executable(train_navigator
    src/train_navigator.cpp
)
target_link_libraries(train_navigator
    ev3_interface
    dqn_network
    pthread
)

# ============================================
# Información de instalación
# ============================================
message(STATUS "===========================================")
message(STATUS "Gyro Boy Self-Balance & Navigator DQN Project")
message(STATUS "===========================================")
message(STATUS "Programas de test:")
message(STATUS "  - test_ev3_ports: Detecta puertos y dispositivos")
message(STATUS "  - test_motors: Prueba los motores")
message(STATUS "  - test_gyro: Prueba el giroscopio")
message(STATUS "  - test_individual_devices: Prueba cada dispositivo")
message(STATUS "")
message(STATUS "Programas de entrenamiento:")
message(STATUS "  - train_gyroboy: Entrena el modelo DQN (requiere giroscopio)")
message(STATUS "  - train_navigator: Entrena navegador autónomo con sensor ultrasónico")
message(STATUS "")
message(STATUS "CUDA: ${CUDA_VERSION}")
message(STATUS "===========================================")

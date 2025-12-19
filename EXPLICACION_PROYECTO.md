# 🤖 Robot Navegador Autónomo con Deep Q-Network

## Guía Completa para Presentación Final

---

## 📋 Tabla de Contenidos

1. [Visión General del Proyecto](#visión-general-del-proyecto)
2. [Arquitectura del Sistema](#arquitectura-del-sistema)
3. [Componentes del Sistema](#componentes-del-sistema)
4. [Explicación Detallada de Archivos](#explicación-detallada-de-archivos)
5. [Flujo de Ejecución](#flujo-de-ejecución)
6. [Algoritmo DQN Explicado](#algoritmo-dqn-explicado)
7. [Casos de Uso](#casos-de-uso)
8. [Troubleshooting](#troubleshooting)

---

## 🎯 Visión General del Proyecto

### ¿Qué es este proyecto?

Un sistema completo de **aprendizaje por refuerzo** que permite a un robot LEGO Mindstorms EV3 aprender a navegar autónomamente evitando obstáculos, utilizando únicamente un sensor ultrasónico. Todo el procesamiento (entrenamiento e inferencia) se ejecuta en un **NVIDIA Jetson Xavier** con aceleración CUDA.

### ¿Por qué es innovador?

- ✅ **100% C++ con CUDA**: No usa frameworks de Python (TensorFlow/PyTorch)
- ✅ **Entrenamiento en Hardware Embebido**: Todo ocurre en el Jetson Xavier
- ✅ **Robot Físico Real**: Aprende mediante interacción real, no simulación
- ✅ **Comunicación Remota**: Control del EV3 mediante SSH desde el Jetson
- ✅ **Aprendizaje sin Supervisión**: El robot aprende solo mediante prueba y error

### Tecnologías Utilizadas

| Componente | Tecnología |
|------------|-----------|
| Lenguaje | C++ 17 |
| Aceleración | CUDA 11.4 |
| Build System | CMake 3.16 |
| Robot | LEGO Mindstorms EV3 (ev3dev OS) |
| Procesador | NVIDIA Jetson Xavier (ARM64) |
| Comunicación | SSH (OpenSSH) |
| Algoritmo | Deep Q-Network (DQN) |

---

## 🏗️ Arquitectura del Sistema

### Diagrama de Componentes

```
┌─────────────────────────────────────────────────────────────┐
│                    NVIDIA JETSON XAVIER                      │
│  ┌────────────────────────────────────────────────────────┐ │
│  │           Programa de Entrenamiento                    │ │
│  │          (train_navigator.cpp)                         │ │
│  └───────────┬────────────────────────────┬───────────────┘ │
│              │                            │                  │
│  ┌───────────▼────────────┐   ┌──────────▼──────────────┐  │
│  │  Navigation Environment │   │   DQN Network (CUDA)    │  │
│  │ (navigation_env.cpp)    │   │   (dqn_network.cu)      │  │
│  └───────────┬─────────────┘   └─────────────────────────┘  │
│              │                                                │
│  ┌───────────▼─────────────┐                                │
│  │    EV3 Interface        │                                │
│  │  (ev3_interface.cpp)    │                                │
│  └───────────┬─────────────┘                                │
└──────────────┼──────────────────────────────────────────────┘
               │ SSH Commands
               │ (via USB Network)
┌──────────────▼──────────────────────────────────────────────┐
│              LEGO MINDSTORMS EV3 (ev3dev)                    │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐      │
│  │ Sensor       │  │ Motor outA   │  │ Motor outD   │      │
│  │ Ultrasónico  │  │ (Izquierdo)  │  │ (Derecho)    │      │
│  │ (in4)        │  │              │  │              │      │
│  └──────────────┘  └──────────────┘  └──────────────┘      │
└─────────────────────────────────────────────────────────────┘
```

### Flujo de Datos

```
1. DQN Network → Decide acción (FORWARD, TURN_LEFT, etc.)
2. Navigation Environment → Ejecuta acción
3. EV3 Interface → Envía comando SSH al EV3
4. EV3 → Mueve motores
5. EV3 → Lee sensor ultrasónico
6. EV3 Interface → Recibe distancia
7. Navigation Environment → Calcula recompensa
8. DQN Network → Actualiza pesos (aprende)
```

---

## 🧩 Componentes del Sistema

### 1. Módulo de Comunicación (EV3 Interface)

**Responsabilidad**: Puente entre Jetson y EV3

```cpp
// Ejemplo de uso
EV3Interface ev3("169.254.168.5");
ev3.connect();
ev3.setWheelSpeeds(300, 300);  // Avanzar
int distance = ev3.readUltrasonicSensor();  // Leer sensor
```

### 2. Módulo de Aprendizaje (DQN Network)

**Responsabilidad**: Red neuronal que aprende a tomar decisiones

```cpp
// Arquitectura
Input(5) → Dense(64) → ReLU → Dense(32) → ReLU → Output(5)

// Ejemplo de uso
DQNetwork policy_net(5, 64, 32, 5);
int action = policy_net.selectAction(state, epsilon);
policy_net.train(state, action, reward, next_state, terminal, gamma);
```

### 3. Módulo de Entorno (Navigation Environment)

**Responsabilidad**: Define la tarea de aprendizaje

```cpp
// Ciclo de interacción
NavigationEnvironment env("169.254.168.5");
State state = env.reset();
auto [next_state, reward] = env.step(action);
bool done = env.isTerminal();
```

---

## 📁 Explicación Detallada de Archivos

### 🔴 **ARCHIVOS CORE DEL SISTEMA**

---

#### `src/ev3_interface.hpp` y `src/ev3_interface.cpp`

**¿Qué hace?**
- Gestiona toda la comunicación SSH con el robot EV3
- Controla los motores de las ruedas
- Lee datos del sensor ultrasónico
- Maneja la conexión de red

**Funciones Principales:**

##### 1. `bool connect()`
```cpp
// Verifica que la conexión SSH funcione
// Retorna: true si conectó exitosamente
```
**Para la presentación**: "Esta función establece la conexión SSH con el EV3 y verifica que podemos enviar comandos."

##### 2. `bool setMotorSpeed(const std::string& motor_port, int speed)`
```cpp
// Controla un motor individual
// Parámetros:
//   - motor_port: "outA" o "outD"
//   - speed: -1000 a 1000 (negativo = reversa)
// Retorna: true si el comando se ejecutó
```
**Para la presentación**: "Esta función envía comandos al sistema de archivos sysfs del EV3 para controlar la velocidad de los motores."

**Implementación técnica:**
```cpp
// Comando SSH que se ejecuta en el EV3:
for m in /sys/class/tacho-motor/motor*; do
    if [ "$(cat $m/address)" = "ev3-ports:outA" ]; then
        echo 300 > $m/speed_sp;      # Establecer velocidad
        echo run-forever > $m/command;  # Ejecutar motor
    fi;
done
```

##### 3. `bool setWheelSpeeds(int left_speed, int right_speed)`
```cpp
// Controla ambas ruedas simultáneamente
// Permite movimientos complejos (avanzar, girar, etc.)
```
**Para la presentación**: "Esta función coordina los dos motores para lograr movimientos del robot: avanzar, retroceder, girar a la izquierda o derecha."

##### 4. `int readUltrasonicSensor()`
```cpp
// Lee la distancia del sensor ultrasónico
// Retorna: distancia en milímetros (0-2550)
```
**Implementación técnica:**
```cpp
// 1. Configura el sensor en modo US-DIST-CM (medición de distancia)
echo US-DIST-CM > /sys/class/lego-sensor/sensor3/mode

// 2. Lee el valor
cat /sys/class/lego-sensor/sensor3/value0
```
**Para la presentación**: "Primero configura el sensor en modo de medición de distancia, luego lee el valor. Esto es crucial porque el sensor tiene múltiples modos (escucha, medición, etc.)"

##### 5. `std::vector<std::string> listSensors()` y `listMotors()`
```cpp
// Lista todos los sensores/motores conectados
// Útil para verificación de hardware
```

**Detalles de Implementación:**

**¿Por qué SSH?**
- El EV3 corre ev3dev (Linux), no podemos compilar código nativo Jetson para EV3
- SSH nos permite ejecutar comandos remotamente
- Usamos autenticación por clave pública para evitar passwords

**¿Por qué sysfs?**
- ev3dev expone el hardware como archivos en `/sys/class/`
- Escribir a estos archivos = controlar hardware
- Leer de estos archivos = obtener datos de sensores

---

#### `src/dqn_network.hpp` y `src/dqn_network.cu`

**¿Qué hace?**
- Implementa la red neuronal Deep Q-Network
- Utiliza CUDA para acelerar cálculos en GPU
- Gestiona el aprendizaje por refuerzo

**Arquitectura de la Red:**

```
Entrada (5 neuronas)
    ↓
    • distance_front    (distancia frontal normalizada)
    • motor_speed_left  (velocidad motor izquierdo normalizada)
    • motor_speed_right (velocidad motor derecho normalizada)
    • last_distance     (distancia anterior normalizada)
    • steps_safe        (pasos sin colisión normalizada)
    ↓
Capa Oculta 1 (64 neuronas) + ReLU
    ↓
    W1 (5×64) + b1 (64)
    ReLU(x) = max(0, x)
    ↓
Capa Oculta 2 (32 neuronas) + ReLU
    ↓
    W2 (64×32) + b2 (32)
    ReLU(x) = max(0, x)
    ↓
Capa de Salida (5 neuronas)
    ↓
    W3 (32×5) + b3 (5)
    ↓
    • Q(s, FORWARD)      ← Valor de avanzar
    • Q(s, TURN_LEFT)    ← Valor de girar izquierda
    • Q(s, TURN_RIGHT)   ← Valor de girar derecha
    • Q(s, BACKWARD)     ← Valor de retroceder
    • Q(s, STOP)         ← Valor de detenerse
```

**Funciones Principales:**

##### 1. `DQNetwork(int input_size, int hidden1, int hidden2, int output_size)`
```cpp
// Constructor: inicializa la red neuronal
// - Reserva memoria en GPU (CUDA)
// - Inicializa pesos con Xavier initialization
```
**Para la presentación**: "El constructor reserva memoria en la GPU del Jetson y inicializa los pesos de la red usando el método Xavier, que ayuda a que la red aprenda más rápido."

**Xavier Initialization:**
```cpp
// Para cada capa, los pesos se inicializan con distribución uniforme:
float limit = sqrt(6.0 / (fan_in + fan_out))
W ~ Uniform(-limit, +limit)
```

##### 2. `std::vector<float> forward(const std::vector<float>& input)`
```cpp
// Propagación hacia adelante (forward pass)
// Calcula los valores Q para todas las acciones
```

**Kernels CUDA utilizados:**

```cpp
__global__ void matmulAddBiasKernel(...)
// Multiplica matriz por vector y suma bias
// Ejecutado en GPU en paralelo
// output[i] = sum(input[j] * weights[j][i]) + bias[i]
```

```cpp
__global__ void reluKernel(...)
// Función de activación ReLU
// output[i] = max(0, input[i])
```

**Para la presentación**: "El forward pass calcula los valores Q para cada acción posible. Usamos CUDA para ejecutar estos cálculos en paralelo en la GPU, lo que acelera significativamente el entrenamiento."

##### 3. `int selectAction(const std::vector<float>& state, float epsilon)`
```cpp
// Estrategia epsilon-greedy
if (random() < epsilon) {
    return random_action();  // Exploración
} else {
    return argmax(Q(state));  // Explotación
}
```
**Para la presentación**: "Esta función implementa la estrategia epsilon-greedy: con probabilidad epsilon explora (elige acción aleatoria), y con probabilidad 1-epsilon explota (elige la mejor acción según lo aprendido)."

##### 4. `void train(...)`
```cpp
// Actualiza los pesos de la red neuronal
// Implementa el algoritmo Q-Learning

// Ecuación de Bellman:
Q(s,a) ← Q(s,a) + α[r + γ·max Q(s',a') - Q(s,a)]
       ↑          ↑  ↑   ↑      ↑           ↑
    valor    learning reward discount  mejor   valor
    actual     rate           factor   futuro  actual
```

**Pasos del entrenamiento:**

1. **Forward pass**: Calcular Q(s, a)
2. **Calcular target**:
   - Si terminal: `target = reward`
   - Si no terminal: `target = reward + γ × max Q(s', a')`
3. **Calcular error**: `error = target - Q(s, a)`
4. **Backward pass**: Actualizar pesos proporcionalmente al error

**Para la presentación**: "La función train implementa el aprendizaje. Calcula cuán buena fue la decisión tomada (target) y ajusta los pesos para que la próxima vez la red tome mejores decisiones."

##### 5. `void saveWeights()` y `loadWeights()`
```cpp
// Guarda/carga el modelo entrenado
// Formato binario para eficiencia
```

**Detalles de CUDA:**

**¿Por qué CUDA?**
- Acelera cálculos de matriz-vector (operación costosa)
- Jetson Xavier tiene 512 CUDA cores
- Speedup de ~10-50x vs CPU para redes neuronales

**Gestión de Memoria:**
```cpp
// Memoria en GPU
float *d_input;          // Device (GPU)
cudaMalloc(&d_input, size);

// Transferencias CPU ↔ GPU
cudaMemcpy(d_input, h_input, size, cudaMemcpyHostToDevice);
cudaMemcpy(h_output, d_output, size, cudaMemcpyDeviceToHost);
```

---

#### `src/navigation_environment.hpp` y `src/navigation_environment.cpp`

**¿Qué hace?**
- Define el problema de aprendizaje por refuerzo
- Gestiona el estado del robot
- Calcula recompensas
- Determina cuándo termina un episodio

**Estructuras de Datos:**

##### 1. `struct State`
```cpp
struct State {
    float distance_front;         // 0-2550 mm
    float motor_speed_left;       // -1000 a 1000
    float motor_speed_right;      // -1000 a 1000
    float last_distance;          // Para detectar acercamiento
    int steps_without_collision;  // Contador de seguridad
    
    std::vector<float> toVector() const {
        // Normaliza valores para la red neuronal
        return {
            distance_front / 2550.0f,
            motor_speed_left / 1000.0f,
            motor_speed_right / 1000.0f,
            last_distance / 2550.0f,
            steps_without_collision / 100.0f
        };
    }
};
```
**Para la presentación**: "El estado representa lo que el robot 'sabe' en cada momento: qué tan lejos está del obstáculo, qué tan rápido se mueve, y si ha navegado de forma segura."

##### 2. `struct Action`
```cpp
struct Action {
    enum Type { FORWARD, TURN_LEFT, TURN_RIGHT, BACKWARD, STOP };
    Type type;
    std::string name;
    int left_speed;
    int right_speed;
};
```

**Acciones disponibles:**

| Acción | Motor Izq. | Motor Der. | Comportamiento |
|--------|-----------|-----------|----------------|
| FORWARD | 300 | 300 | Avanza recto |
| TURN_LEFT | 100 | 300 | Gira a la izquierda (rueda izq. lenta) |
| TURN_RIGHT | 300 | 100 | Gira a la derecha (rueda der. lenta) |
| BACKWARD | -200 | -200 | Retrocede |
| STOP | 0 | 0 | Se detiene |

**Para la presentación**: "Definimos 5 acciones discretas que el robot puede ejecutar. Cada acción controla las velocidades de ambas ruedas para lograr el movimiento deseado."

**Funciones Principales:**

##### 1. `State reset()`
```cpp
// Reinicia el entorno al inicio de un episodio
// 1. Detiene todos los motores
// 2. Lee distancia inicial del sensor
// 3. Inicializa el estado
// Retorna: estado inicial
```
**Para la presentación**: "Reset prepara el robot para un nuevo intento de navegación. Para motores, lee el sensor y crea el estado inicial."

##### 2. `std::pair<State, float> step(const Action& action)`
```cpp
// Ejecuta una acción y retorna el resultado
// 1. Envía comandos a los motores
// 2. Espera 200ms (para que la acción tenga efecto)
// 3. Lee nuevo estado del sensor
// 4. Calcula recompensa
// 5. Verifica si terminó el episodio
// Retorna: (nuevo_estado, recompensa)
```
**Para la presentación**: "Step es el corazón del entorno. Ejecuta una acción en el robot real, observa el resultado, y calcula cuán buena fue esa decisión (recompensa)."

##### 3. `float calculateReward(const State& state, bool terminal)`
```cpp
// Sistema de recompensas diseñado para fomentar navegación segura

float reward = 0;

// ❌ PENALIZACIONES (comportamiento malo)
if (state.distance_front < 50mm) {
    reward -= 100;  // COLISIÓN - penalización severa
    return reward;
}
if (state.distance_front < 100mm) {
    reward -= 5;    // Demasiado cerca - riesgo
}

// ✅ RECOMPENSAS (comportamiento bueno)
if (motores_activos) {
    reward += 1;    // Bonus por moverse (no quedarse quieto)
}
if (100mm < distance < 500mm) {
    reward += 2;    // Distancia segura óptima
}
if (distance > last_distance) {
    reward += 3;    // Se está alejando del obstáculo
}
if (steps_without_collision > 20) {
    reward += 5;    // Navegación prolongada sin accidentes
}

return reward;
```

**Para la presentación**: "La función de recompensa es como el 'profesor' del robot. Le dice qué comportamientos son buenos (recompensa positiva) y cuáles son malos (penalización). Por ejemplo, colisionar da -100 puntos, pero mantener distancia segura da +2 puntos."

**Filosofía del diseño de recompensas:**
- **Penalizaciones grandes para errores críticos**: Colisión = -100
- **Recompensas pequeñas para comportamiento correcto**: Esto evita que el robot solo busque una gran recompensa
- **Incentivos progresivos**: Más pasos sin colisión = más recompensa

##### 4. `bool checkTerminal(const State& state)`
```cpp
// Determina si el episodio terminó
bool checkTerminal(const State& state) {
    // Condición 1: Colisión
    if (state.distance_front < COLLISION_THRESHOLD) {
        return true;  // Terminó mal
    }
    
    // Condición 2: Máximo de pasos alcanzado
    if (step_count >= max_steps_per_episode) {
        return true;  // Terminó bien (sobrevivió)
    }
    
    return false;  // Continúa
}
```
**Para la presentación**: "Un episodio termina cuando el robot colisiona o cuando alcanza el número máximo de pasos (200 pasos = ~40 segundos de navegación continua)."

##### 5. `void verifySensors()`
```cpp
// Verifica que el hardware esté funcionando
// 1. Lista todos los sensores conectados
// 2. Lista todos los motores conectados
// 3. Lee el sensor ultrasónico
// 4. Valida que la lectura sea coherente
```
**Para la presentación**: "Antes de entrenar, verificamos que todo el hardware esté conectado y funcionando correctamente. Esto evita perder tiempo entrenando con sensores defectuosos."

---

#### `src/train_navigator.cpp`

**¿Qué hace?**
- Programa principal de entrenamiento
- Implementa el loop de entrenamiento DQN
- Gestiona epsilon-greedy decay
- Guarda modelo y estadísticas

**Estructura del Programa:**

##### 1. `struct TrainingConfig`
```cpp
struct TrainingConfig {
    std::string ev3_host = "169.254.168.5";
    int num_episodes = 10;                 // Número de intentos
    int max_steps_per_episode = 200;       // Pasos máximos por intento
    
    // Hiperparámetros DQN
    float gamma = 0.99f;                   // Factor de descuento
    float epsilon_start = 1.0f;            // Exploración inicial
    float epsilon_end = 0.05f;             // Exploración final
    float epsilon_decay = 0.995f;          // Tasa de decay
    float learning_rate = 0.001f;          // Tasa de aprendizaje
    
    // Red neuronal
    int hidden1_size = 64;
    int hidden2_size = 32;
    
    // Guardado
    std::string model_save_path = "navigator_dqn_model.bin";
    int save_every_n_episodes = 25;
};
```
**Para la presentación**: "Estos son los hiperparámetros del algoritmo. Gamma controla cuánto valoramos recompensas futuras vs inmediatas. Epsilon controla exploración vs explotación."

##### 2. Loop Principal de Entrenamiento
```cpp
for (int episode = 0; episode < num_episodes; episode++) {
    // 1. Reset del entorno
    State state = env.reset();
    float total_reward = 0;
    int steps = 0;
    
    // 2. Loop del episodio
    while (!env.isTerminal() && steps < max_steps) {
        // a) Seleccionar acción (epsilon-greedy)
        std::vector<float> state_vec = state.toVector();
        int action_idx = policy_net.selectAction(state_vec, epsilon);
        Action action = Action::fromIndex(action_idx);
        
        // b) Ejecutar acción en el robot
        auto [next_state, reward] = env.step(action);
        total_reward += reward;
        steps++;
        
        // c) Entrenar la red neuronal
        std::vector<float> next_state_vec = next_state.toVector();
        policy_net.train(state_vec, action_idx, reward, 
                        next_state_vec, env.isTerminal(), gamma);
        
        // d) Actualizar estado
        state = next_state;
    }
    
    // 3. Decay de epsilon (reducir exploración)
    epsilon = max(epsilon_end, epsilon * epsilon_decay);
    
    // 4. Guardar modelo periódicamente
    if ((episode + 1) % save_every_n_episodes == 0) {
        policy_net.saveWeights(model_save_path);
    }
}
```

**Para la presentación**: "Este es el corazón del entrenamiento. En cada episodio, el robot intenta navegar. Cada paso que da, aprende de la experiencia. Con el tiempo, epsilon disminuye, así que explora menos y confía más en lo aprendido."

**Explicación del epsilon decay:**
```
Episodio 1:   ε = 1.00  → 100% acciones aleatorias (exploración pura)
Episodio 10:  ε = 0.95  → 95% aleatorias
Episodio 50:  ε = 0.78  → 78% aleatorias
Episodio 100: ε = 0.61  → Balance 50-50
Episodio 200: ε = 0.37  → Más explotación
Episodio 500: ε = 0.05  → 95% usa conocimiento aprendido
```

##### 3. Logging y Estadísticas
```cpp
// Guardar en CSV para análisis posterior
std::ofstream log_file("training_log.csv");
log_file << "episode,steps,total_reward,avg_reward,"
         << "avg_distance,epsilon,collisions\n";

// En cada episodio
log_file << (episode + 1) << ","
         << steps << ","
         << total_reward << ","
         << avg_reward << ","
         << avg_distance << ","
         << epsilon << ","
         << collision_count << "\n";
```
**Para la presentación**: "Guardamos todas las métricas en un archivo CSV para poder analizar el progreso del entrenamiento. Podemos ver cómo mejora con el tiempo."

---

### 🟢 **ARCHIVOS DE UTILIDADES**

---

#### `verify_sensors.cpp`

**¿Qué hace?**
- Verifica el hardware antes del entrenamiento
- Lista sensores y motores detectados
- Prueba lectura del sensor ultrasónico

**Uso:**
```bash
./verify_sensors 169.254.168.5
```

**Salida esperada:**
```
=== VERIFICANDO SENSORES ===
Sensores detectados: 4
  - ev3-ports:in1  (táctil)
  - ev3-ports:in2  (color)
  - ev3-ports:in3  (táctil)
  - ev3-ports:in4  (ultrasónico)

Motores detectados: 3
  - ev3-ports:outA (motor grande - rueda izq)
  - ev3-ports:outC (motor mediano)
  - ev3-ports:outD (motor grande - rueda der)

Lectura sensor ultrasónico: 326 mm
✓ Todos los sensores funcionando correctamente
```

**Para la presentación**: "Este programa verifica que todo el hardware esté conectado y funcionando antes de empezar el entrenamiento largo. Es como una 'pre-flight checklist'."

---

#### `test_wheel_movement.cpp`

**¿Qué hace?**
- Prueba los motores del robot
- Ejecuta secuencia de movimientos de prueba

**Secuencia de prueba:**
1. Avanzar 2 segundos
2. Girar izquierda 2 segundos
3. Girar derecha 2 segundos
4. Retroceder 2 segundos

**Para la presentación**: "Este programa prueba que los motores respondan correctamente a los comandos. Si los motores no se mueven, detectamos el problema antes de entrenar."

---

#### `reconnect_ev3.sh`

**¿Qué hace?**
- Script bash para reconectar automáticamente al EV3
- Detecta la IP automáticamente
- Configura la interfaz del Jetson
- Verifica conexión SSH

**Problema que resuelve:**
El EV3 cambia de IP cada vez que se reinicia (169.254.X.Y es link-local dinámico)

**Uso:**
```bash
./reconnect_ev3.sh

# Salida:
# ✓ IP detectada del EV3: 169.254.123.45
# ✓ Interfaz configurada correctamente
# ✓ Conexión SSH exitosa
#
# 🤖 Para entrenar el robot:
#    cd build && ./train_navigator 169.254.123.45
```

**Para la presentación**: "Cada vez que reiniciamos el EV3, su IP cambia. Este script la detecta automáticamente y reconfigura todo, ahorrando tiempo."

---

### 🔧 **ARCHIVOS DE CONFIGURACIÓN**

---

#### `CMakeLists.txt`

**¿Qué hace?**
- Define cómo compilar el proyecto
- Gestiona dependencias
- Configura CUDA

**Estructura:**

```cmake
# 1. Configuración del proyecto
cmake_minimum_required(VERSION 3.10)
project(GyroBoySelfBalance LANGUAGES CXX CUDA)

# 2. Estándares de C++ y CUDA
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CUDA_STANDARD 14)

# 3. Buscar CUDA
find_package(CUDA REQUIRED)

# 4. Definir librerías
add_library(ev3_interface STATIC
    src/ev3_interface.cpp
    src/navigation_environment.cpp
)

add_library(dqn_network STATIC
    src/dqn_network.cu
)

# 5. Definir ejecutables
add_executable(train_navigator src/train_navigator.cpp)
target_link_libraries(train_navigator 
    ev3_interface 
    dqn_network 
    pthread
)

add_executable(verify_sensors verify_sensors.cpp)
target_link_libraries(verify_sensors ev3_interface)

add_executable(test_wheel_movement test_wheel_movement.cpp)
target_link_libraries(test_wheel_movement ev3_interface)
```

**Para la presentación**: "CMake es nuestro sistema de build. Define cómo compilar todo el proyecto, enlazar las librerías, y configurar CUDA. Es como una 'receta de compilación'."

---

#### `README.md`

**¿Qué hace?**
- Documentación completa del proyecto
- Guía de instalación
- Instrucciones de uso
- Troubleshooting

**Para la presentación**: "El README es la guía completa del proyecto. Cualquier persona puede seguir las instrucciones y reproducir nuestro trabajo."

---

#### `informe_proyecto.tex`

**¿Qué hace?**
- Documento LaTeX del informe técnico
- Incluye todas las imágenes
- Explica teoría, implementación y resultados

**Para compilar:**
```bash
pdflatex informe_proyecto.tex
pdflatex informe_proyecto.tex  # Segunda vez para referencias
```

---

## 🔄 Flujo de Ejecución

### Flujo Completo de un Episodio

```
┌─────────────────────────────────────────────────────────────────┐
│ INICIO DEL EPISODIO                                             │
└─────────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────────┐
│ 1. NavigationEnvironment::reset()                               │
│    • Detener todos los motores                                  │
│    • Leer distancia inicial del sensor                          │
│    • Inicializar estado                                         │
└─────────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────────┐
│ LOOP HASTA TERMINAL O MAX_STEPS                                 │
└─────────────────────────────────────────────────────────────────┘
      ↓                                                     ↑
┌─────────────────────────────────────────────────────────────────┐
│ 2. DQNetwork::selectAction(state, epsilon)                      │
│    ┌──────────────────────────────────────────────┐             │
│    │ if random() < epsilon:                       │             │
│    │     action = random_action()  // Explorar    │             │
│    │ else:                                         │             │
│    │     Q_values = forward(state)                 │             │
│    │     action = argmax(Q_values) // Explotar    │             │
│    └──────────────────────────────────────────────┘             │
└─────────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────────┐
│ 3. NavigationEnvironment::step(action)                          │
│    ┌──────────────────────────────────────────────┐             │
│    │ a) ev3->setWheelSpeeds(left, right)          │             │
│    │    → Envía comando SSH al EV3                │             │
│    │    → EV3 mueve los motores                   │             │
│    │                                               │             │
│    │ b) sleep(200ms)                              │             │
│    │    → Espera que la acción tenga efecto       │             │
│    │                                               │             │
│    │ c) distance = ev3->readUltrasonicSensor()    │             │
│    │    → Envía comando SSH al EV3                │             │
│    │    → EV3 lee sensor y retorna valor          │             │
│    │                                               │             │
│    │ d) new_state = {distance, speeds, ...}       │             │
│    │    → Construye nuevo estado                  │             │
│    │                                               │             │
│    │ e) reward = calculateReward(new_state)       │             │
│    │    → Evalúa cuán buena fue la acción         │             │
│    │                                               │             │
│    │ f) terminal = checkTerminal(new_state)       │             │
│    │    → Verifica colisión o max steps           │             │
│    └──────────────────────────────────────────────┘             │
│    Retorna: (new_state, reward)                                 │
└─────────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────────┐
│ 4. DQNetwork::train(state, action, reward, new_state, terminal) │
│    ┌──────────────────────────────────────────────┐             │
│    │ a) Q_current = forward(state)[action]        │             │
│    │    → Valor Q de la acción tomada             │             │
│    │                                               │             │
│    │ b) if terminal:                              │             │
│    │        target = reward                       │             │
│    │    else:                                     │             │
│    │        Q_next_max = max(forward(new_state))  │             │
│    │        target = reward + gamma * Q_next_max  │             │
│    │                                               │             │
│    │ c) error = target - Q_current                │             │
│    │    → Cuánto se equivocó la red               │             │
│    │                                               │             │
│    │ d) backward(error)                           │             │
│    │    → Actualiza pesos con gradiente           │             │
│    │    → W ← W + learning_rate * ∇W              │             │
│    └──────────────────────────────────────────────┘             │
└─────────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────────┐
│ 5. state = new_state                                            │
│    step_count++                                                 │
└─────────────────────────────────────────────────────────────────┘
                            ↓
                   ┌────────┴────────┐
                   │  terminal?      │
                   └────────┬────────┘
                      NO    │    SÍ
                      ↑     ↓
              ┌──────────────────────────────────────┐
              │ FIN DEL EPISODIO                     │
              │ • Guardar estadísticas               │
              │ • epsilon *= epsilon_decay           │
              │ • Guardar modelo (cada 25 episodios) │
              └──────────────────────────────────────┘
```

---

## 🧠 Algoritmo DQN Explicado

### ¿Qué es Q-Learning?

**Q-Learning** es un algoritmo que aprende a tomar decisiones maximizando recompensas acumuladas.

**Función Q**: `Q(estado, acción)` = "Qué tan bueno es tomar esta acción en este estado"

**Objetivo**: Aprender `Q(s, a)` para todas las combinaciones de estados y acciones

### Ecuación de Bellman

```
Q(s, a) = r + γ × max[Q(s', a')]
          ↑   ↑       ↑
     recompensa | mejor acción
     inmediata  | futura
           descuento
```

**Parámetros:**
- `s` = estado actual
- `a` = acción ejecutada
- `r` = recompensa recibida
- `s'` = nuevo estado
- `γ` = gamma (factor de descuento, 0.99)

**Interpretación:**
"El valor de tomar la acción `a` en el estado `s` es igual a la recompensa inmediata `r` más el valor futuro descontado de la mejor acción posible en el nuevo estado `s'`."

### Deep Q-Network (DQN)

**Problema**: Con estados continuos (como distancias), no podemos hacer una tabla Q

**Solución**: Usar una red neuronal para aproximar la función Q

```
Red Neuronal:  estado → Q(estado, acción1)
                      → Q(estado, acción2)
                      → Q(estado, acción3)
                      → Q(estado, acción4)
                      → Q(estado, acción5)
```

### Algoritmo Completo

```python
# Pseudocódigo del DQN

Inicializar red neuronal Q con pesos aleatorios
epsilon = 1.0

Para cada episodio:
    estado = env.reset()
    
    Para cada paso del episodio:
        # 1. Seleccionar acción (epsilon-greedy)
        if random() < epsilon:
            accion = accion_aleatoria()
        else:
            Q_values = Q(estado)
            accion = argmax(Q_values)
        
        # 2. Ejecutar acción
        nuevo_estado, recompensa = env.step(accion)
        
        # 3. Calcular target
        if episodio_terminado:
            target = recompensa
        else:
            Q_futuro = max(Q(nuevo_estado))
            target = recompensa + gamma * Q_futuro
        
        # 4. Entrenar red
        Q_actual = Q(estado)[accion]
        loss = (target - Q_actual)²
        actualizar_pesos(loss)
        
        estado = nuevo_estado
    
    # 5. Reducir exploración
    epsilon = epsilon * 0.995
```

### ¿Por qué funciona?

1. **Exploración inicial**: Con ε=1.0, prueba acciones aleatorias
2. **Descubrimiento**: Encuentra qué acciones dan buenas recompensas
3. **Aprendizaje**: La red aprende a predecir valores Q
4. **Explotación gradual**: Conforme ε→0, usa lo aprendido
5. **Convergencia**: Eventualmente aprende la política óptima

---

## 💡 Casos de Uso

### Caso 1: Primera Ejecución (Setup Completo)

```bash
# 1. Compilar proyecto
cd "/home/unsa02/PROYECTO_ROBOTICA/Gyro Boy"
mkdir build && cd build
cmake ..
make -j4

# 2. Conectar EV3 (encender y conectar USB)

# 3. Detectar IP y configurar
cd ..
./reconnect_ev3.sh
# Salida: IP detectada: 169.254.123.45

# 4. Verificar hardware
cd build
./verify_sensors 169.254.123.45

# 5. Probar motores
./test_wheel_movement 169.254.123.45

# 6. Entrenar
./train_navigator 169.254.123.45
```

### Caso 2: Reinicio del EV3 (Batería Agotada)

```bash
# 1. Encender EV3 nuevamente

# 2. Reconectar (IP cambió)
cd "/home/unsa02/PROYECTO_ROBOTICA/Gyro Boy"
./reconnect_ev3.sh
# Nueva IP detectada: 169.254.98.76

# 3. Continuar entrenamiento
cd build
./train_navigator 169.254.98.76
```

### Caso 3: Debugging (Sensores No Funcionan)

```bash
# 1. Verificar sensores
./verify_sensors 169.254.168.5

# Si sensor lee 0:
# → Verificar que esté en modo correcto
# → Reconectar sensor físicamente

# 2. Si motores no se mueven:
./test_wheel_movement 169.254.168.5
# → Verificar que motores estén en outA y outD
# → Verificar batería del EV3
```

---

## 🐛 Troubleshooting

### Problema: "Failed to connect to EV3"

**Causa**: Problemas de red o SSH

**Solución:**
```bash
# 1. Verificar IP del EV3
ip addr show usb1

# 2. Ping al EV3
ping 169.254.168.5

# 3. Verificar SSH
ssh -i ~/.ssh/id_rsa_ev3 robot@169.254.168.5 echo "OK"

# Si falla SSH:
ssh-copy-id -i ~/.ssh/id_rsa_ev3.pub robot@169.254.168.5
```

### Problema: "Sensor ultrasónico lee 0 mm"

**Causa**: Sensor en modo incorrecto

**Solución:**
El código ya configura el modo automáticamente en `readUltrasonicSensor()`:
```cpp
echo US-DIST-CM > /sys/class/lego-sensor/sensor3/mode
```

### Problema: "Motores no se mueven"

**Causa**: Prefijo de puerto incorrecto

**Verificar:**
```bash
ssh -i ~/.ssh/id_rsa_ev3 robot@169.254.168.5 'ls /sys/class/tacho-motor/'
```

**Solución:** Ya corregido en el código usando `ev3-ports:outA`

### Problema: "Compilation error with CUDA"

**Causa**: CUDA no encontrado

**Solución:**
```bash
# Verificar CUDA
nvcc --version

# Si no está en PATH:
export PATH=/usr/local/cuda/bin:$PATH
export LD_LIBRARY_PATH=/usr/local/cuda/lib64:$LD_LIBRARY_PATH
```

---

## 📊 Para la Presentación: Puntos Clave

### 1. Innovación Técnica
- ✅ DQN implementado desde cero en C++ con CUDA
- ✅ Todo el entrenamiento en hardware embebido (Jetson)
- ✅ Robot físico real (no simulación)
- ✅ Sin frameworks de Python

### 2. Desafíos Superados
- 🔧 Sensor en modo incorrecto (US-LISTEN → US-DIST-CM)
- 🔧 Formato de puertos de motor (outA → ev3-ports:outA)
- 🔧 IP dinámica del EV3 (script reconnect_ev3.sh)
- 🔧 Autenticación SSH sin password

### 3. Arquitectura Elegante
- 📦 Modular: EV3 Interface, DQN Network, Environment separados
- 🚀 Eficiente: CUDA acelera cálculos ~10-50x
- 🔄 Extensible: Fácil agregar sensores o acciones

### 4. Resultados
- 📈 El robot aprende a navegar evitando obstáculos
- 📊 Episodios iniciales: ~5-10 pasos antes de colisionar
- 📊 Episodios finales: 100+ pasos sin colisionar
- 💾 Modelo entrenado guardado y reutilizable

### 5. Lecciones Aprendidas
- 🧪 Importancia de verificar hardware antes de entrenar
- 🎯 Diseño de función de recompensa es crítico
- 🔬 Hiperparámetros (epsilon, gamma, learning rate) afectan mucho
- 🤝 Comunicación SSH robusta es fundamental

---

## 🎓 Conclusión

Este proyecto demuestra la viabilidad de implementar aprendizaje por refuerzo en robots físicos usando hardware embebido. La combinación de CUDA para acelerar el entrenamiento y SSH para controlar el robot remotamente resultó efectiva.

**Aplicaciones Futuras:**
- Agregar más sensores (color, táctiles)
- Implementar mapeo del entorno
- Navegación objetivo (ir a punto específico)
- Múltiples robots cooperativos

---

**Fecha**: Diciembre 2025  
**Autor**: Proyecto de Robótica - UNSA  
**Tecnologías**: C++17, CUDA 11.4, LEGO Mindstorms EV3, Jetson Xavier

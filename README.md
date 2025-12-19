# Robot Navegador Autónomo con DQN en CUDA

Proyecto de Deep Q-Network (DQN) implementado en C++ con CUDA para entrenar un robot LEGO Mindstorms EV3 en navegación autónoma, ejecutándose completamente en Jetson Xavier.

## 📋 Descripción

Este proyecto implementa un sistema de aprendizaje por refuerzo (DQN) que entrena un robot EV3 para navegar autónomamente evitando obstáculos usando un sensor ultrasónico. El entrenamiento y la inferencia se ejecutan completamente en el Jetson Xavier utilizando aceleración por CUDA.

## 🤖 Hardware

- **Jetson Xavier** (ARM64) con CUDA 11.4
- **LEGO Mindstorms EV3** con ev3dev OS
- **Conexión**: USB (IP predeterminada: 169.254.168.5)

### Sensores disponibles:
- Sensor ultrasónico (in4) - *usado para detección de obstáculos*
- Sensor de color (in2)
- 2x Sensores táctiles (in1, in3)

### Motores:
- 2x Motores grandes (ruedas)
- 1x Motor mediano

## 🏗️ Arquitectura del Sistema

### Estado (5 dimensiones):
1. `distance_front`: Distancia frontal medida por sensor ultrasónico
2. `motor_speed_left`: Velocidad del motor izquierdo
3. `motor_speed_right`: Velocidad del motor derecho
4. `last_distance`: Distancia anterior (para detectar acercamiento)
5. `steps_without_collision`: Pasos desde la última colisión

### Acciones (5 discretas):
1. **FORWARD**: Avanzar recto (300, 300)
2. **TURN_LEFT**: Girar izquierda (100, 300)
3. **TURN_RIGHT**: Girar derecha (300, 100)
4. **BACKWARD**: Retroceder (-200, -200)
5. **STOP**: Detenerse (0, 0)

### Red Neuronal DQN:
```
Input Layer (5) → Hidden1 (64) → Hidden2 (32) → Output Layer (5)
```

### Hiperparámetros:
- **Learning Rate**: 0.001
- **Gamma (descuento)**: 0.99
- **Epsilon**: 1.0 → 0.05 (decay: 0.995)
- **Episodios**: 500
- **Pasos por episodio**: 200

## 📊 Sistema de Recompensas

| Acción | Recompensa | Descripción |
|--------|-----------|-------------|
| Moverse | +1 | Por ejecutar cualquier acción de movimiento |
| Distancia segura (100-500mm) | +2 | Mantiene distancia óptima |
| Alejarse de obstáculo | +3 | Distancia aumentó respecto al paso anterior |
| >20 pasos sin colisión | +5 | Bonificación por navegación segura |
| Acercarse demasiado (<100mm) | -5 | Penalización por riesgo |
| **Colisión (<50mm)** | **-100** | Penalización severa y término del episodio |

## 🔧 Compilación

### Requisitos:
- CMake 3.10+
- CUDA 11.4+
- C++17
- SSH configurado con clave pública para EV3

### Pasos:

```bash
cd "Gyro Boy"
mkdir build && cd build
cmake ..
make -j4
```

## 🚀 Uso

### 1. Verificar Conexión y Sensores

Antes de entrenar, verifica que todos los sensores funcionen correctamente:

```bash
cd build
./verify_sensors 169.254.168.5
```

**Salida esperada:**
```
╔════════════════════════════════════════════╗
║   VERIFICACIÓN DE SENSORES PARA NAVEGACIÓN ║
╚════════════════════════════════════════════╝

=== VERIFICANDO SENSORES ===
Sensores detectados: 4
  - ev3-ports:in1:lego-ev3-touch
  - ev3-ports:in2:lego-ev3-color
  - ev3-ports:in3:lego-ev3-touch
  - ev3-ports:in4:lego-ev3-us

Motores detectados: 3
  - tacho-motor outA
  - tacho-motor outC
  - tacho-motor outD

Lectura sensor ultrasónico: 345.0 mm
✓ Todos los sensores funcionando correctamente
```

### 2. Entrenar el Robot

Inicia el entrenamiento del navegador autónomo:

```bash
cd build
./train_navigator 169.254.168.5
```

**Salida esperada:**
```
╔════════════════════════════════════════════╗
║   AUTONOMOUS NAVIGATOR DQN TRAINING        ║
╚════════════════════════════════════════════╝

Configuration:
  EV3 Host: 169.254.168.5
  Episodes: 500
  Max Steps: 200
  Learning Rate: 0.001

Initializing Navigation Environment...
Initializing DQN networks...
State dimension: 5
Number of actions: 5

==================================================
Starting training...
Actions: FORWARD, TURN_LEFT, TURN_RIGHT, BACKWARD, STOP
==================================================

--- Episode 1 ---
  Step 20: distance=234mm, action=TURN_LEFT, reward=6.0
  Step 40: distance=456mm, action=FORWARD, reward=6.0
  ...
```

### 3. Monitorear el Progreso

Durante el entrenamiento, el sistema:
- Muestra el progreso cada 5 episodios
- Guarda el modelo cada 25 episodios en `navigator_dqn_model.bin`
- Registra métricas en `training_log.csv`

## 📁 Estructura del Proyecto

```
Gyro Boy/
├── src/
│   ├── ev3_interface.hpp/cpp          # Interfaz SSH con EV3
│   ├── navigation_environment.hpp/cpp # Entorno de navegación
│   ├── dqn_network.hpp/cu             # Red neuronal con CUDA
│   ├── train_navigator.cpp            # Programa de entrenamiento
│   └── gyro_environment.hpp/cpp       # [No usado] Entorno de balance
│
├── test_ev3_ports.cpp                 # Test detección de dispositivos
├── test_motors.cpp                    # Test de motores
├── test_gyro.cpp                      # Test de giroscopio
├── test_individual_devices.cpp        # Test individual de sensores
├── verify_sensors.cpp                 # Verificación de sensores
│
├── CMakeLists.txt                     # Configuración de compilación
├── info.sh                            # Script de información
└── README.md                          # Este archivo
```

## 🔌 Conexión con EV3

### Configurar Red USB:

Si la IP del EV3 cambia (ocurre en cada reinicio):

```bash
# Detectar la nueva IP del EV3
ip addr show usb1

# Configurar interfaz del Jetson
sudo ip addr add <IP_JETSON>/16 dev usb1

# Ejemplo:
sudo ip addr add 169.254.168.1/16 dev usb1
```

### Configurar SSH sin Contraseña:

```bash
# Generar clave SSH (si no existe)
ssh-keygen -t rsa -f ~/.ssh/id_rsa_ev3

# Copiar clave pública al EV3
ssh-copy-id -i ~/.ssh/id_rsa_ev3.pub robot@169.254.168.5

# Verificar conexión
ssh -i ~/.ssh/id_rsa_ev3 robot@169.254.168.5 echo "Conexión OK"
```

## 📊 Archivos Generados

### Durante el Entrenamiento:

1. **`navigator_dqn_model.bin`**: Modelo entrenado (guardado cada 25 episodios)
2. **`training_log.csv`**: Log de entrenamiento con columnas:
   - episode
   - steps
   - total_reward
   - avg_reward
   - avg_distance
   - epsilon
   - collisions

### Ejemplo de `training_log.csv`:
```csv
episode,steps,total_reward,avg_reward,avg_distance,epsilon,collisions
1,45,125.5,125.5,234.5,0.995,0
2,67,156.2,140.8,287.3,0.990,1
3,103,201.7,161.1,312.8,0.985,0
...
```

## 🧪 Programas de Prueba

### Test de Puertos y Dispositivos:
```bash
./test_ev3_ports
```

### Test de Motores:
```bash
./test_motors
```

### Test Individual de Sensores:
```bash
./test_individual_devices
```

## 🐛 Resolución de Problemas

### Problema: "Failed to connect to EV3"
**Solución**: Verificar IP y conexión SSH
```bash
ping 169.254.168.5
ssh -i ~/.ssh/id_rsa_ev3 robot@169.254.168.5
```

### Problema: "Lectura de sensor inválida"
**Solución**: Verificar que el sensor ultrasónico esté en el puerto in4
```bash
./verify_sensors 169.254.168.5
```

### Problema: IP cambia en cada reinicio
**Solución**: Usar el comando para reconfigurar la interfaz USB
```bash
sudo ip addr add $(ip addr show usb1 | grep "inet.*scope" | awk '{print $2}' | cut -d'/' -f1 | sed 's/\.[0-9]*$/.1/')/16 dev usb1
```

## 📈 Optimización

### Para mejorar el rendimiento:

1. **Ajustar hiperparámetros** en `train_navigator.cpp`:
   - Aumentar `hidden1_size` y `hidden2_size` para mayor capacidad
   - Ajustar `learning_rate` (probar 0.0001 - 0.01)
   - Modificar `gamma` para balance exploración/explotación

2. **Modificar recompensas** en `navigation_environment.cpp`:
   - Función `calculateReward()` línea ~130
   - Ajustar umbrales de distancia
   - Añadir nuevos incentivos

3. **Cambiar acciones** en `navigation_environment.hpp`:
   - Función `Action::fromIndex()` línea ~32
   - Modificar velocidades de motores
   - Añadir nuevas acciones

## 📝 Notas

- **Limitaciones**: El robot actual NO tiene giroscopio, por lo que el proyecto original de "Gyro Boy" (auto-balance) no es posible
- **Alternativa implementada**: Navegación autónoma usando sensor ultrasónico
- **Ejecución completa en Jetson**: Todo el entrenamiento e inferencia ocurre en el Jetson Xavier, no requiere PC externo
- **CUDA**: Acelera el cálculo de la red neuronal durante el entrenamiento

## 🎓 Referencias

- [Deep Q-Learning](https://arxiv.org/abs/1312.5602)
- [ev3dev Documentation](https://www.ev3dev.org/)
- [CUDA Programming Guide](https://docs.nvidia.com/cuda/)

## 👨‍💻 Autor

Proyecto desarrollado para el curso de Robótica usando LEGO Mindstorms EV3 y Jetson Xavier.

---

**Última actualización**: 2024
**Versión**: 1.0

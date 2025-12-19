#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <vector>
#include <map>
#include <thread>
#include <chrono>

namespace fs = std::filesystem;

class Device {
protected:
    std::string base_path;
    
    std::string readAttribute(const std::string& attr) {
        std::ifstream file(base_path + "/" + attr);
        if (!file.is_open()) {
            return "N/A";
        }
        std::string value;
        std::getline(file, value);
        return value;
    }
    
    void writeAttribute(const std::string& attr, const std::string& value) {
        std::ofstream file(base_path + "/" + attr);
        if (!file.is_open()) {
            throw std::runtime_error("No se pudo escribir en " + attr);
        }
        file << value;
        file.close();
    }

public:
    Device(const std::string& path) : base_path(path) {}
    virtual std::string getAddress() { return readAttribute("address"); }
    virtual std::string getPath() { return base_path; }
};

class Motor : public Device {
public:
    Motor(const std::string& path) : Device(path) {}
    
    std::string getDriverName() const { 
        std::ifstream file(base_path + "/driver_name");
        if (!file.is_open()) return "N/A";
        std::string value;
        std::getline(file, value);
        return value;
    }
    
    int getPosition() {
        try { return std::stoi(readAttribute("position")); }
        catch (...) { return 0; }
    }
    
    void stop() { writeAttribute("command", "stop"); }
    void reset() { writeAttribute("command", "reset"); }
    void setSpeed(int speed) { writeAttribute("speed_sp", std::to_string(speed)); }
    void setTimeSp(int time_ms) { writeAttribute("time_sp", std::to_string(time_ms)); }
    void runTimed() { writeAttribute("command", "run-timed"); }
    std::string getState() { return readAttribute("state"); }
    
    void testMotor() {
        std::string port = getAddress();
        std::cout << "\n╔════════════════════════════════════════╗" << std::endl;
        std::cout << "║  PROBANDO MOTOR EN PUERTO: " << port << "         ║" << std::endl;
        std::cout << "╚════════════════════════════════════════╝" << std::endl;
        
        try {
            stop();
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
            reset();
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
            
            std::cout << "  Driver: " << getDriverName() << std::endl;
            std::cout << "  Posición inicial: " << getPosition() << std::endl;
            
            // Test 1: Girar hacia adelante
            std::cout << "\n  → Girando ADELANTE a velocidad 400 por 2s..." << std::endl;
            setSpeed(400);
            setTimeSp(2000);
            runTimed();
            std::this_thread::sleep_for(std::chrono::milliseconds(2500));
            std::cout << "    Posición: " << getPosition() << " | Estado: " << getState() << std::endl;
            
            // Test 2: Girar hacia atrás
            std::cout << "  → Girando ATRÁS a velocidad -400 por 2s..." << std::endl;
            setSpeed(-400);
            setTimeSp(2000);
            runTimed();
            std::this_thread::sleep_for(std::chrono::milliseconds(2500));
            std::cout << "    Posición: " << getPosition() << " | Estado: " << getState() << std::endl;
            
            // Test 3: Velocidad baja
            std::cout << "  → Girando DESPACIO a velocidad 200 por 1s..." << std::endl;
            setSpeed(200);
            setTimeSp(1000);
            runTimed();
            std::this_thread::sleep_for(std::chrono::milliseconds(1500));
            std::cout << "    Posición: " << getPosition() << " | Estado: " << getState() << std::endl;
            
            stop();
            std::cout << "\n  ✓ Test completado para motor en puerto " << port << std::endl;
            
        } catch (const std::exception& e) {
            std::cout << "  ✗ Error: " << e.what() << std::endl;
        }
    }
};

class Sensor : public Device {
public:
    Sensor(const std::string& path) : Device(path) {}
    
    std::string getDriverName() const {
        std::ifstream file(base_path + "/driver_name");
        if (!file.is_open()) return "N/A";
        std::string value;
        std::getline(file, value);
        return value;
    }
    
    std::string getMode() { return readAttribute("mode"); }
    
    void setMode(const std::string& mode) {
        writeAttribute("mode", mode);
    }
    
    std::vector<std::string> getModes() {
        std::string modes_str = readAttribute("modes");
        std::vector<std::string> modes;
        std::string mode;
        for (char c : modes_str) {
            if (c == ' ') {
                if (!mode.empty()) {
                    modes.push_back(mode);
                    mode.clear();
                }
            } else {
                mode += c;
            }
        }
        if (!mode.empty()) modes.push_back(mode);
        return modes;
    }
    
    int getValue(int index) {
        try {
            return std::stoi(readAttribute("value" + std::to_string(index)));
        } catch (...) {
            return 0;
        }
    }
    
    void testSensor() {
        std::string port = getAddress();
        std::string driver = getDriverName();
        
        std::cout << "\n╔════════════════════════════════════════╗" << std::endl;
        std::cout << "║  PROBANDO SENSOR EN PUERTO: " << port << "        ║" << std::endl;
        std::cout << "╚════════════════════════════════════════╝" << std::endl;
        std::cout << "  Tipo: " << driver << std::endl;
        std::cout << "  Modo actual: " << getMode() << std::endl;
        
        auto modes = getModes();
        std::cout << "  Modos disponibles: ";
        for (const auto& m : modes) {
            std::cout << m << " ";
        }
        std::cout << std::endl;
        
        // Probar cada modo disponible
        for (const auto& mode : modes) {
            std::cout << "\n  → Probando modo: " << mode << std::endl;
            try {
                setMode(mode);
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                
                std::cout << "    Leyendo valores durante 3 segundos..." << std::endl;
                for (int i = 0; i < 6; i++) {
                    std::cout << "    [" << i*0.5 << "s] ";
                    
                    // Leer hasta 8 valores posibles
                    bool hasValue = false;
                    for (int j = 0; j < 8; j++) {
                        std::string val_path = base_path + "/value" + std::to_string(j);
                        if (fs::exists(val_path)) {
                            std::cout << "val" << j << "=" << getValue(j) << " ";
                            hasValue = true;
                        }
                    }
                    if (!hasValue) {
                        std::cout << "No data";
                    }
                    std::cout << std::endl;
                    
                    std::this_thread::sleep_for(std::chrono::milliseconds(500));
                }
            } catch (const std::exception& e) {
                std::cout << "    ✗ Error en modo " << mode << ": " << e.what() << std::endl;
            }
        }
        
        std::cout << "\n  ✓ Test completado para sensor en puerto " << port << std::endl;
    }
};

std::map<std::string, Motor> findAllMotors() {
    std::map<std::string, Motor> motors;
    std::string motor_path = "/sys/class/tacho-motor";
    
    if (!fs::exists(motor_path)) {
        return motors;
    }
    
    for (const auto& entry : fs::directory_iterator(motor_path)) {
        if (entry.is_symlink() || entry.is_directory()) {
            Motor motor(entry.path().string());
            motors.emplace(motor.getAddress(), motor);
        }
    }
    
    return motors;
}

std::map<std::string, Sensor> findAllSensors() {
    std::map<std::string, Sensor> sensors;
    std::string sensor_path = "/sys/class/lego-sensor";
    
    if (!fs::exists(sensor_path)) {
        return sensors;
    }
    
    for (const auto& entry : fs::directory_iterator(sensor_path)) {
        if (entry.is_symlink() || entry.is_directory()) {
            Sensor sensor(entry.path().string());
            sensors.emplace(sensor.getAddress(), sensor);
        }
    }
    
    return sensors;
}

int main() {
    std::cout << "══════════════════════════════════════════════════" << std::endl;
    std::cout << "  TEST INDIVIDUAL DE DISPOSITIVOS GYRO BOY" << std::endl;
    std::cout << "══════════════════════════════════════════════════" << std::endl;
    
    // Detectar todos los dispositivos
    auto motors = findAllMotors();
    auto sensors = findAllSensors();
    
    std::cout << "\n📋 RESUMEN DE DISPOSITIVOS DETECTADOS:" << std::endl;
    std::cout << "   Motores encontrados: " << motors.size() << std::endl;
    for (const auto& [port, motor] : motors) {
        std::cout << "     - Puerto " << port << ": " << motor.getDriverName() << std::endl;
    }
    
    std::cout << "   Sensores encontrados: " << sensors.size() << std::endl;
    for (const auto& [port, sensor] : sensors) {
        std::cout << "     - Puerto " << port << ": " << sensor.getDriverName() << std::endl;
    }
    
    if (motors.empty() && sensors.empty()) {
        std::cout << "\n✗ No se detectaron dispositivos. Verifica las conexiones." << std::endl;
        return 1;
    }
    
    std::cout << "\n══════════════════════════════════════════════════" << std::endl;
    std::cout << "  INICIANDO PRUEBAS INDIVIDUALES" << std::endl;
    std::cout << "══════════════════════════════════════════════════" << std::endl;
    
    // Probar cada motor individualmente
    for (auto& [port, motor] : motors) {
        motor.testMotor();
        std::cout << "\nPresiona Enter para continuar con el siguiente dispositivo...";
        std::cin.get();
    }
    
    // Probar cada sensor individualmente
    for (auto& [port, sensor] : sensors) {
        sensor.testSensor();
        std::cout << "\nPresiona Enter para continuar con el siguiente dispositivo...";
        std::cin.get();
    }
    
    std::cout << "\n══════════════════════════════════════════════════" << std::endl;
    std::cout << "  ✓ TODAS LAS PRUEBAS COMPLETADAS" << std::endl;
    std::cout << "══════════════════════════════════════════════════" << std::endl;
    
    return 0;
}

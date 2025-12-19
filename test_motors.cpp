#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <vector>
#include <thread>
#include <chrono>

namespace fs = std::filesystem;

class Motor {
private:
    std::string base_path;
    
    void writeAttribute(const std::string& attr, const std::string& value) {
        std::ofstream file(base_path + "/" + attr);
        if (!file.is_open()) {
            throw std::runtime_error("No se pudo escribir en " + attr);
        }
        file << value;
        file.close();
    }
    
    std::string readAttribute(const std::string& attr) {
        std::ifstream file(base_path + "/" + attr);
        if (!file.is_open()) {
            return "N/A";
        }
        std::string value;
        std::getline(file, value);
        return value;
    }
    
public:
    Motor(const std::string& path) : base_path(path) {}
    
    std::string getAddress() {
        return readAttribute("address");
    }
    
    std::string getDriverName() {
        return readAttribute("driver_name");
    }
    
    int getPosition() {
        try {
            return std::stoi(readAttribute("position"));
        } catch (...) {
            return 0;
        }
    }
    
    void stop() {
        writeAttribute("command", "stop");
    }
    
    void reset() {
        writeAttribute("command", "reset");
    }
    
    void setSpeed(int speed) {
        writeAttribute("speed_sp", std::to_string(speed));
    }
    
    void setPosition(int position) {
        writeAttribute("position_sp", std::to_string(position));
    }
    
    void setTimeSp(int time_ms) {
        writeAttribute("time_sp", std::to_string(time_ms));
    }
    
    void runForever() {
        writeAttribute("command", "run-forever");
    }
    
    void runTimed() {
        writeAttribute("command", "run-timed");
    }
    
    void runToAbsPos() {
        writeAttribute("command", "run-to-abs-pos");
    }
    
    void runToRelPos() {
        writeAttribute("command", "run-to-rel-pos");
    }
    
    std::string getState() {
        return readAttribute("state");
    }
    
    void printInfo() {
        std::cout << "  Puerto: " << getAddress() << std::endl;
        std::cout << "  Driver: " << getDriverName() << std::endl;
        std::cout << "  Posición: " << getPosition() << std::endl;
        std::cout << "  Estado: " << getState() << std::endl;
    }
};

std::vector<Motor> findAllMotors() {
    std::vector<Motor> motors;
    std::string motor_path = "/sys/class/tacho-motor";
    
    if (!fs::exists(motor_path)) {
        std::cout << "No se encontró el directorio de motores" << std::endl;
        return motors;
    }
    
    for (const auto& entry : fs::directory_iterator(motor_path)) {
        if (entry.is_symlink() || entry.is_directory()) {
            motors.push_back(Motor(entry.path().string()));
        }
    }
    
    return motors;
}

void testMotorMovement(Motor& motor, const std::string& port) {
    std::cout << "\n--- Probando motor en puerto " << port << " ---" << std::endl;
    
    try {
        // Detener motor
        std::cout << "Deteniendo motor..." << std::endl;
        motor.stop();
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        
        // Reset posición
        std::cout << "Reseteando posición..." << std::endl;
        motor.reset();
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        
        std::cout << "Posición inicial: " << motor.getPosition() << std::endl;
        
        // Test 1: Girar en una dirección por 2 segundos
        std::cout << "\nTest 1: Girando a velocidad 300 por 2 segundos..." << std::endl;
        motor.setSpeed(300);
        motor.setTimeSp(2000);
        motor.runTimed();
        std::this_thread::sleep_for(std::chrono::milliseconds(2500));
        std::cout << "Posición después de girar: " << motor.getPosition() << std::endl;
        
        // Test 2: Girar en dirección opuesta
        std::cout << "\nTest 2: Girando a velocidad -300 por 2 segundos..." << std::endl;
        motor.setSpeed(-300);
        motor.setTimeSp(2000);
        motor.runTimed();
        std::this_thread::sleep_for(std::chrono::milliseconds(2500));
        std::cout << "Posición final: " << motor.getPosition() << std::endl;
        
        // Detener
        motor.stop();
        std::cout << "✓ Test completado exitosamente para puerto " << port << std::endl;
        
    } catch (const std::exception& e) {
        std::cout << "✗ Error durante el test: " << e.what() << std::endl;
    }
}

int main() {
    std::cout << "==================================================" << std::endl;
    std::cout << "  TEST DE MOTORES LEGO EV3 GYRO BOY" << std::endl;
    std::cout << "==================================================" << std::endl;
    
    auto motors = findAllMotors();
    
    if (motors.empty()) {
        std::cout << "\n✗ No se detectaron motores. Verifica que el EV3 esté conectado." << std::endl;
        return 1;
    }
    
    std::cout << "\n✓ Se detectaron " << motors.size() << " motores" << std::endl;
    
    for (size_t i = 0; i < motors.size(); i++) {
        std::cout << "\nMotor " << (i + 1) << ":" << std::endl;
        motors[i].printInfo();
    }
    
    std::cout << "\n==================================================" << std::endl;
    std::cout << "  INICIANDO PRUEBAS DE MOVIMIENTO" << std::endl;
    std::cout << "==================================================" << std::endl;
    
    for (size_t i = 0; i < motors.size(); i++) {
        testMotorMovement(motors[i], motors[i].getAddress());
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
    
    std::cout << "\n==================================================" << std::endl;
    std::cout << "  TODAS LAS PRUEBAS COMPLETADAS" << std::endl;
    std::cout << "==================================================" << std::endl;
    
    return 0;
}

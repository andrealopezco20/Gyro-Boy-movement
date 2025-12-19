#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

struct DeviceInfo {
    std::string path;
    std::string type;
    std::string address;
};

std::string readSysfsAttribute(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return "N/A";
    }
    std::string value;
    std::getline(file, value);
    return value;
}

void detectMotors() {
    std::cout << "\n=== DETECTANDO MOTORES ===" << std::endl;
    std::string motor_path = "/sys/class/tacho-motor";
    
    if (!fs::exists(motor_path)) {
        std::cout << "No se encontró el directorio de motores: " << motor_path << std::endl;
        return;
    }
    
    std::vector<DeviceInfo> motors;
    for (const auto& entry : fs::directory_iterator(motor_path)) {
        if (entry.is_symlink() || entry.is_directory()) {
            std::string path = entry.path().string();
            DeviceInfo motor;
            motor.path = path;
            motor.type = readSysfsAttribute(path + "/driver_name");
            motor.address = readSysfsAttribute(path + "/address");
            motors.push_back(motor);
        }
    }
    
    if (motors.empty()) {
        std::cout << "No se detectaron motores." << std::endl;
    } else {
        std::cout << "Motores detectados: " << motors.size() << std::endl;
        for (size_t i = 0; i < motors.size(); i++) {
            std::cout << "\nMotor " << i + 1 << ":" << std::endl;
            std::cout << "  Path: " << motors[i].path << std::endl;
            std::cout << "  Tipo: " << motors[i].type << std::endl;
            std::cout << "  Puerto: " << motors[i].address << std::endl;
            std::cout << "  Posición: " << readSysfsAttribute(motors[i].path + "/position") << std::endl;
            std::cout << "  Estado: " << readSysfsAttribute(motors[i].path + "/state") << std::endl;
        }
    }
}

void detectSensors() {
    std::cout << "\n=== DETECTANDO SENSORES ===" << std::endl;
    std::string sensor_path = "/sys/class/lego-sensor";
    
    if (!fs::exists(sensor_path)) {
        std::cout << "No se encontró el directorio de sensores: " << sensor_path << std::endl;
        return;
    }
    
    std::vector<DeviceInfo> sensors;
    for (const auto& entry : fs::directory_iterator(sensor_path)) {
        if (entry.is_symlink() || entry.is_directory()) {
            std::string path = entry.path().string();
            DeviceInfo sensor;
            sensor.path = path;
            sensor.type = readSysfsAttribute(path + "/driver_name");
            sensor.address = readSysfsAttribute(path + "/address");
            sensors.push_back(sensor);
        }
    }
    
    if (sensors.empty()) {
        std::cout << "No se detectaron sensores." << std::endl;
    } else {
        std::cout << "Sensores detectados: " << sensors.size() << std::endl;
        for (size_t i = 0; i < sensors.size(); i++) {
            std::cout << "\nSensor " << i + 1 << ":" << std::endl;
            std::cout << "  Path: " << sensors[i].path << std::endl;
            std::cout << "  Tipo: " << sensors[i].type << std::endl;
            std::cout << "  Puerto: " << sensors[i].address << std::endl;
            
            // Para sensores de giroscopio
            std::string mode = readSysfsAttribute(sensors[i].path + "/mode");
            std::cout << "  Modo: " << mode << std::endl;
            
            // Leer valores
            for (int j = 0; j < 8; j++) {
                std::string value_path = sensors[i].path + "/value" + std::to_string(j);
                if (fs::exists(value_path)) {
                    std::cout << "  value" << j << ": " << readSysfsAttribute(value_path) << std::endl;
                }
            }
        }
    }
}

void detectPorts() {
    std::cout << "\n=== DETECTANDO PUERTOS ===" << std::endl;
    std::string port_path = "/sys/class/lego-port";
    
    if (!fs::exists(port_path)) {
        std::cout << "No se encontró el directorio de puertos: " << port_path << std::endl;
        return;
    }
    
    for (const auto& entry : fs::directory_iterator(port_path)) {
        if (entry.is_symlink() || entry.is_directory()) {
            std::string path = entry.path().string();
            std::cout << "\nPuerto: " << fs::path(path).filename() << std::endl;
            std::cout << "  Dirección: " << readSysfsAttribute(path + "/address") << std::endl;
            std::cout << "  Modo: " << readSysfsAttribute(path + "/mode") << std::endl;
            std::cout << "  Status: " << readSysfsAttribute(path + "/status") << std::endl;
        }
    }
}

int main() {
    std::cout << "==================================================" << std::endl;
    std::cout << "  TEST DE CONEXIÓN LEGO EV3 GYRO BOY" << std::endl;
    std::cout << "==================================================" << std::endl;
    
    detectPorts();
    detectMotors();
    detectSensors();
    
    std::cout << "\n==================================================" << std::endl;
    std::cout << "  TEST COMPLETADO" << std::endl;
    std::cout << "==================================================" << std::endl;
    
    return 0;
}

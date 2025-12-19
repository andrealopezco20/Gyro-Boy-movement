#include "ev3_interface.hpp"
#include <iostream>
#include <thread>
#include <chrono>

int main(int argc, char** argv) {
    std::string ev3_host = "169.254.168.5";
    
    if (argc > 1) {
        ev3_host = argv[1];
    }
    
    std::cout << "╔════════════════════════════════════════════╗" << std::endl;
    std::cout << "║      TEST DE MOVIMIENTO DE RUEDAS          ║" << std::endl;
    std::cout << "╚════════════════════════════════════════════╝" << std::endl;
    std::cout << "\nHost EV3: " << ev3_host << std::endl;
    std::cout << std::string(50, '=') << "\n" << std::endl;
    
    try {
        ev3::EV3Interface ev3(ev3_host);
        
        if (!ev3.connect()) {
            std::cerr << "❌ Error: No se pudo conectar al EV3" << std::endl;
            return 1;
        }
        
        std::cout << "✓ Conectado al EV3\n" << std::endl;
        
        // Test 1: Avanzar
        std::cout << "🔸 Test 1: Avanzar ambas ruedas (300, 300)" << std::endl;
        ev3.setWheelSpeeds(300, 300);
        std::this_thread::sleep_for(std::chrono::seconds(2));
        ev3.stopAllMotors();
        std::cout << "   ✓ Detenido\n" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        // Test 2: Girar izquierda
        std::cout << "🔸 Test 2: Girar izquierda (100, 300)" << std::endl;
        ev3.setWheelSpeeds(100, 300);
        std::this_thread::sleep_for(std::chrono::seconds(2));
        ev3.stopAllMotors();
        std::cout << "   ✓ Detenido\n" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        // Test 3: Girar derecha
        std::cout << "🔸 Test 3: Girar derecha (300, 100)" << std::endl;
        ev3.setWheelSpeeds(300, 100);
        std::this_thread::sleep_for(std::chrono::seconds(2));
        ev3.stopAllMotors();
        std::cout << "   ✓ Detenido\n" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        // Test 4: Retroceder
        std::cout << "🔸 Test 4: Retroceder (-200, -200)" << std::endl;
        ev3.setWheelSpeeds(-200, -200);
        std::this_thread::sleep_for(std::chrono::seconds(2));
        ev3.stopAllMotors();
        std::cout << "   ✓ Detenido\n" << std::endl;
        
        std::cout << "\n✅ Todos los tests completados!" << std::endl;
        std::cout << "Los motores deberían haberse movido en cada prueba.\n" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}

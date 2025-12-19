#include "navigation_environment.hpp"
#include <iostream>
#include <unistd.h>

int main(int argc, char** argv) {
    std::string ev3_host = "169.254.168.5";
    
    if (argc > 1) {
        ev3_host = argv[1];
    }
    
    std::cout << "╔════════════════════════════════════════════╗" << std::endl;
    std::cout << "║   VERIFICACIÓN DE SENSORES PARA NAVEGACIÓN ║" << std::endl;
    std::cout << "╚════════════════════════════════════════════╝" << std::endl;
    std::cout << "\nHost EV3: " << ev3_host << std::endl;
    std::cout << std::string(50, '=') << "\n" << std::endl;
    
    try {
        navigation::NavigationEnvironment env(ev3_host);
        
        std::cout << "\nVerificando sensores disponibles...\n" << std::endl;
        env.verifySensors();
        
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "Probando lectura del sensor ultrasónico..." << std::endl;
        std::cout << std::string(50, '=') << "\n" << std::endl;
        
        for (int i = 0; i < 10; i++) {
            int distance = env.readUltrasonicDistance();
            std::cout << "Lectura " << (i+1) << ": " << distance << " mm" << std::endl;
            sleep(1);
        }
        
        std::cout << "\n✅ Verificación completa!" << std::endl;
        std::cout << "El robot está listo para entrenar.\n" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "\n❌ Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}

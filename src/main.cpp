#include "cli.h"
#include <iostream>

int main() {
    std::cout << "========================================\n";
    std::cout << "🧠 Proyecto Final: Simulación Funcional de un Núcleo de S.O.\n";
    std::cout << "Autores: Simón Tovar Tabares, Alexander Vargas, Felipe Gómez\n";
    std::cout << "Profesor: Diego Iván Cruz Ordieres\n";
    std::cout << "========================================\n\n";

    CLI cli;
    cli.run();
    return 0;
}

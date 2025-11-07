#include "cli.h"
#include <iostream>

int main() {
    std::cout << "========================================\n";
    std::cout << "Proyecto Final: Simulacion Funcional de un Nucleo de S.O.\n";
    std::cout << "Autores: Simon Tovar Tabares, Alexander Vargas, Felipe Gomez\n";
    std::cout << "Profesor: Diego Ivan Cruz Ordieres\n";
    std::cout << "========================================\n\n";

    CLI cli;
    cli.run();
    return 0;
}

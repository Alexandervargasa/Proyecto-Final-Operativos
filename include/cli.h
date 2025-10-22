#pragma once
#include "scheduler.h"
#include "memory.h"

class CLI {
public:
    CLI();          // Constructor
    void run();     // Ejecuta la interfaz de línea de comandos (CLI)

private:
    Scheduler scheduler_;  // Planificador de procesos
    Memory memory_;        // Gestor de memoria
};

#pragma once
#include "scheduler.h"
#include "memory.h"
#include "disk.h"
#include "sync.h"
#include "io.h"
#include "memory_advanced.h"

class CLI {
public:
    CLI();          // Constructor
    ~CLI();         // Destructor
    void run();     // Ejecuta la interfaz de línea de comandos (CLI)

private:
    Scheduler scheduler_;  // Planificador de procesos
    Memory memory_;        // Gestor de memoria
    Disk disk_;            // Planificador de disco
    IOSimulator io_sim_;
    PFFMemory* pff_memory_;  // Pointer porque puede no estar inicializado
};
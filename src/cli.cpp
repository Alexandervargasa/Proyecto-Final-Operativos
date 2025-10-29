#include "cli.h"
#include "scheduler.h"
#include "memory.h"
#include "process.h"
#include <iostream>
#include <sstream>

CLI::CLI() : scheduler_(4), memory_(3) {}

void CLI::run() {
    std::cout << "========================================\n";
    std::cout << "🧠 Simulador de Núcleo de Sistema Operativo\n";
    std::cout << "Autores: Simón Tovar Tabares, Alexander Vargas, Felipe Gómez\n";
    std::cout << "Profesor: Diego Iván Cruz Ordieres\n";
    std::cout << "Proyecto Final - 2025-II\n";
    std::cout << "========================================\n";
    std::cout << "Comandos disponibles:\n";
    std::cout << "  ➤ addproc <pid> <burst>      Agrega un nuevo proceso\n";
    std::cout << "  ➤ run rr                    Ejecuta planificación Round Robin\n";
    std::cout << "  ➤ run sjf                   Ejecuta planificación SJF\n";
    std::cout << "  ➤ mem <frames> <p1 p2 ...>  Simula acceso a páginas\n";
    std::cout << "  ➤ help                      Muestra esta ayuda\n";
    std::cout << "  ➤ exit                      Cierra el simulador\n";
    std::cout << "========================================\n\n";

    std::string input;
    while (true) {
        std::cout << "> ";
        std::getline(std::cin, input);
        std::istringstream iss(input);
        std::string cmd;
        iss >> cmd;

        if (cmd == "exit") {
            std::cout << "👋 Cerrando simulador...\n";
            break;
        } 
        else if (cmd == "help") {
            std::cout << "📘 Comandos disponibles:\n";
            std::cout << "  addproc <pid> <burst>\n";
            std::cout << "  run rr\n";
            std::cout << "  run sjf\n";
            std::cout << "  mem <frames> <p1 p2 ...>\n";
            std::cout << "  help\n";
            std::cout << "  exit\n";
        } 
        else if (cmd == "addproc") {
            int pid, burst;
            if (iss >> pid >> burst) {
                Process p;
                p.pid = pid;
                p.name = "P" + std::to_string(pid);
                p.arrival = 0;
                p.burst = burst;
                p.remaining = burst;
                p.priority = 0;

                scheduler_.add_process(p);

                std::cout << "✅ Proceso agregado: PID=" << pid 
                          << ", Burst=" << burst << " unidades\n";
            } else {
                std::cout << "⚠️  Uso correcto: addproc <pid> <burst>\n";
            }
        } 
        else if (cmd == "run") {
            std::string algo;
            if (iss >> algo) {
                if (algo == "rr") {
                    std::cout << "🚀 Ejecutando planificación Round Robin...\n";
                    scheduler_.run(SchedulerAlgo::RR);
                } 
                else if (algo == "sjf") {
                    std::cout << "🚀 Ejecutando planificación Shortest Job First...\n";
                    scheduler_.run(SchedulerAlgo::SJF);
                } 
                else {
                    std::cout << "⚠️  Algoritmo desconocido. Usa 'rr' o 'sjf'.\n";
                }
            } else {
                std::cout << "⚠️  Uso correcto: run <rr|sjf>\n";
            }
        } 
        else if (cmd == "mem") {
            int frames;
            if (iss >> frames) {
                memory_ = Memory(frames);
                std::vector<int> pages;
                int p;
                while (iss >> p) pages.push_back(p);

                std::cout << "🔹 Simulación de memoria (frames=" << frames << ")\n";
                std::cout << "----------------------------------------\n";
                for (int page : pages)
                    memory_.access(page);
                std::cout << "----------------------------------------\n";
                std::cout << "✅ Simulación de memoria completada.\n";
                memory_.print_stats();  // ✅ Muestra estadísticas al final
            } else {
                std::cout << "⚠️  Uso correcto: mem <frames> <p1 p2 ...>\n";
            }
        } 
        else {
            std::cout << "⚠️  Comando desconocido. Escribe 'help' para ver opciones.\n";
        }
    }
}

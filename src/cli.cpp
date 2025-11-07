#include "cli.h"
#include "scheduler.h"
#include "memory.h"
#include "disk.h"
#include "sync.h"
#include "process.h"
#include <iostream>
#include <sstream>

CLI::CLI() : scheduler_(4), memory_(3), disk_(200), io_sim_(2, 10), pff_memory_(nullptr) {}

CLI::~CLI() {
    if (pff_memory_) delete pff_memory_;
}

void CLI::run() {
    std::cout << "========================================\n";
    std::cout << "Simulador de Nucleo de Sistema Operativo\n";
    std::cout << "Autores: Simon Tovar Tabares, Alexander Vargas, Felipe Gomez\n";
    std::cout << "Profesor: Diego Ivan Cruz Ordieres\n";
    std::cout << "Proyecto Final - 2025-II\n";
    std::cout << "========================================\n";
    std::cout << "Comandos disponibles:\n";
    std::cout << "  - PROCESOS:\n";
    std::cout << "    . addproc <pid> <burst>      Agrega un nuevo proceso\n";
    std::cout << "    . run rr                    Ejecuta planificacion Round Robin\n";
    std::cout << "    . run sjf                   Ejecuta planificacion SJF\n";
    std::cout << "  - MEMORIA:\n";
    std::cout << "    . mem <frames> <p1 p2 ...>  Simula acceso a paginas\n";
    std::cout << "  - DISCO:\n";
    std::cout << "    . disk <head> <c1 c2 ...>   Compara algoritmos de disco\n";
    std::cout << "    . diskrun <algo> <head> <c1 c2 ...>  Ejecuta un algoritmo especifico\n";
    std::cout << "  - SINCRONIZACION:\n";
    std::cout << "    . philosophers <num> <sec>  Cena de los filosofos\n";
    std::cout << "    . prodcons <p> <c> <buf> <sec>  Productor-Consumidor\n";
    std::cout << "    . readwrite <r> <w> <sec>   Lectores-Escritores\n";
    std::cout << "  - I/O:\n";
    std::cout << "    . iostart                   Inicia simulador de I/O\n";
    std::cout << "    . iostop                    Detiene simulador de I/O\n";
    std::cout << "    . iojob <dev> <pri> <sz> <lat>  Agrega trabajo de I/O\n";
    std::cout << "    . iostats                   Estadísticas de I/O\n";
    std::cout << "    . ioqueue                   Ver cola de trabajos\n";
    std::cout << "    . buffer write <dato>       Escribir en buffer\n";
    std::cout << "    . buffer read               Leer del buffer\n";
    std::cout << "    . buffer status             Estado del buffer\n";
    std::cout << "  - MEMORIA AVANZADA (PFF):\n";
    std::cout << "    . pff init <ini> <min> <max> <up> <low> <win>  Inicializar PFF\n";
    std::cout << "    . pff run <p1 p2 ...>       Ejecutar simulacion\n";
    std::cout << "    . pff stats                 Ver estadisticas\n";
    std::cout << "    . pff state                 Ver estado actual\n";
    std::cout << "  - OTROS:\n";
    std::cout << "    . help                      Muestra esta ayuda\n";
    std::cout << "    . exit                      Cierra el simulador\n";
    std::cout << "========================================\n\n";

    std::string input;
    while (true) {
        std::cout << "> ";
        std::getline(std::cin, input);
        std::istringstream iss(input);
        std::string cmd;
        iss >> cmd;

        if (cmd == "exit") {
            std::cout << "Cerrando simulador...\n";
            break;
        } 
        else if (cmd == "help") {
            std::cout << ". Comandos disponibles:\n";
            std::cout << "  - PROCESOS:\n";
            std::cout << "    addproc <pid> <burst>\n";
            std::cout << "    run rr\n";
            std::cout << "    run sjf\n";
            std::cout << "  - MEMORIA:\n";
            std::cout << "    mem <frames> <p1 p2 ...>\n";
            std::cout << "  - DISCO:\n";
            std::cout << "    disk <head> <c1 c2 ...>\n";
            std::cout << "    diskrun <algo> <head> <c1 c2 ...>\n";
            std::cout << "  - SINCRONIZACION:\n";
            std::cout << "    philosophers <num> <sec>\n";
            std::cout << "    prodcons <p> <c> <buf> <sec>\n";
            std::cout << "    readwrite <r> <w> <sec>\n";
            std::cout << "  - I/O:\n";
            std::cout << "    iostart\n";
            std::cout << "    iostop\n";
            std::cout << "    iojob <dev> <pri> <size> <lat>\n";
            std::cout << "    iostats\n";
            std::cout << "    ioqueue\n";
            std::cout << "    buffer <write|read|status>\n";
            std::cout << "  - MEMORIA AVANZADA (PFF):\n";
            std::cout << "    pff init <inicial> <min> <max> <upper> <lower> <ventana>\n";
            std::cout << "    pff run <p1 p2 ...>\n";
            std::cout << "    pff stats\n";
            std::cout << "    pff state\n";
            std::cout << "  - OTROS:\n";
            std::cout << "    help\n";
            std::cout << "    exit\n";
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

                std::cout << "-Proceso agregado: PID=" << pid 
                          << ", Burst=" << burst << " unidades\n";
            } else {
                std::cout << "Uso correcto: addproc <pid> <burst>\n";
            }
        } 
        else if (cmd == "run") {
            std::string algo;
            if (iss >> algo) {
                if (algo == "rr") {
                    std::cout << "Ejecutando planificacion Round Robin...\n";
                    scheduler_.run(SchedulerAlgo::RR);
                } 
                else if (algo == "sjf") {
                    std::cout << "Ejecutando planificacion Shortest Job First...\n";
                    scheduler_.run(SchedulerAlgo::SJF);
                } 
                else {
                    std::cout << "Algoritmo desconocido. Usa 'rr' o 'sjf'.\n";
                }
            } else {
                std::cout << "Uso correcto: run <rr|sjf>\n";
            }
        } 
        else if (cmd == "mem") {
            int frames;
            if (iss >> frames) {
                memory_ = Memory(frames);
                std::vector<int> pages;
                int p;
                while (iss >> p) pages.push_back(p);

                std::cout << "- Simulacion de memoria (frames=" << frames << ")\n";
                std::cout << "----------------------------------------\n";
                for (int page : pages)
                    memory_.access(page);
                std::cout << "----------------------------------------\n";
                std::cout << "Simulacion de memoria completada.\n";
                memory_.print_stats();
            } else {
                std::cout << "Uso correcto: mem <frames> <p1 p2 ...>\n";
            }
        }
        else if (cmd == "disk") {
            int head;
            if (iss >> head) {
                std::vector<int> requests;
                int cyl;
                while (iss >> cyl) requests.push_back(cyl);

                if (!requests.empty()) {
                    disk_.set_head_position(head);
                    disk_.compare_algorithms(requests);
                } else {
                    std::cout << "Debes especificar al menos una solicitud de cilindro.\n";
                }
            } else {
                std::cout << "Uso correcto: disk <head_position> <c1 c2 c3 ...>\n";
                std::cout << "     Ejemplo: disk 50 82 170 43 140 24 16 190\n";
            }
        }
        else if (cmd == "diskrun") {
            std::string algo;
            int head;
            if (iss >> algo >> head) {
                std::vector<int> requests;
                int cyl;
                while (iss >> cyl) requests.push_back(cyl);

                if (!requests.empty()) {
                    disk_.set_head_position(head);
                    
                    DiskAlgo disk_algo;
                    if (algo == "fcfs") {
                        disk_algo = DiskAlgo::FCFS;
                        std::cout << "Ejecutando FCFS (First Come First Serve)...\n";
                    } else if (algo == "sstf") {
                        disk_algo = DiskAlgo::SSTF;
                        std::cout << "Ejecutando SSTF (Shortest Seek Time First)...\n";
                    } else if (algo == "scan") {
                        disk_algo = DiskAlgo::SCAN;
                        std::cout << "Ejecutando SCAN (Elevator Algorithm)...\n";
                    } else {
                        std::cout << "Algoritmo desconocido. Usa 'fcfs', 'sstf' o 'scan'.\n";
                        continue;
                    }
                    
                    DiskStats stats = disk_.schedule(requests, disk_algo);
                    disk_.visualize_movement(stats);
                } else {
                    std::cout << "Debes especificar al menos una solicitud de cilindro.\n";
                }
            } else {
                std::cout << "Uso correcto: diskrun <algo> <head> <c1 c2 c3 ...>\n";
                std::cout << "     Algoritmos: fcfs, sstf, scan\n";
                std::cout << "     Ejemplo: diskrun sstf 50 82 170 43 140 24 16 190\n";
            }
        }
        else if (cmd == "philosophers") {
            int num, seconds;
            if (iss >> num >> seconds) {
                if (num < 2) {
                    std::cout << "Debe haber al menos 2 filósofos.\n";
                } else if (seconds < 1) {
                    std::cout << "La duracion debe ser al menos 1 segundo.\n";
                } else {
                    DiningPhilosophers dp(num);
                    dp.start_simulation(seconds);
                }
            } else {
                std::cout << "Uso correcto: philosophers <num_filosofos> <segundos>\n";
                std::cout << "     Ejemplo: philosophers 5 10\n";
            }
        }
        else if (cmd == "prodcons") {
            int producers, consumers, buffer_size, seconds;
            if (iss >> producers >> consumers >> buffer_size >> seconds) {
                if (producers < 1 || consumers < 1) {
                    std::cout << "Debe haber al menos 1 productor y 1 consumidor.\n";
                } else if (buffer_size < 1) {
                    std::cout << "El tamaño del buffer debe ser al menos 1.\n";
                } else if (seconds < 1) {
                    std::cout << "La duración debe ser al menos 1 segundo.\n";
                } else {
                    ProducerConsumerSim pcs(producers, consumers, buffer_size);
                    pcs.start_simulation(seconds);
                }
            } else {
                std::cout << "Uso correcto: prodcons <productores> <consumidores> <buffer_size> <segundos>\n";
                std::cout << "     Ejemplo: prodcons 2 3 5 10\n";
            }
        }
        else if (cmd == "readwrite") {
            int readers, writers, seconds;
            if (iss >> readers >> writers >> seconds) {
                if (readers < 1 || writers < 1) {
                    std::cout << "⚠️  Debe haber al menos 1 lector y 1 escritor.\n";
                } else if (seconds < 1) {
                    std::cout << "La duracion debe ser al menos 1 segundo.\n";
                } else {
                    ReadersWritersSim rws(readers, writers);
                    rws.start_simulation(seconds);
                }
            } else {
                std::cout << "Uso correcto: readwrite <lectores> <escritores> <segundos>\n";
                std::cout << "     Ejemplo: readwrite 3 2 10\n";
            }
        }
                // ========== COMANDOS DE I/O ==========
        else if (cmd == "iostart") {
            std::cout << "Iniciando simulador de I/O...\n";
            io_sim_.start();
        }
        else if (cmd == "iostop") {
            std::cout << "Deteniendo simulador de I/O...\n";
            io_sim_.stop();
        }
        else if (cmd == "iojob") {
            std::string device;
            int priority, size, latency;
            if (iss >> device >> priority >> size >> latency) {
                if (priority < 1 || priority > 10) {
                    std::cout << "⚠️  La prioridad debe estar entre 1 y 10.\n";
                } else if (size < 1) {
                    std::cout << "⚠️  El tamaño debe ser al menos 1 KB.\n";
                } else if (latency < 1) {
                    std::cout << "⚠️  La latencia debe ser al menos 1 ms.\n";
                } else {
                    io_sim_.submit_job(device, priority, size, latency);
                }
            } else {
                std::cout << "Uso correcto: iojob <dispositivo> <prioridad> <tamaño_KB> <latencia_ms>\n";
                std::cout << "     Ejemplo: iojob printer 5 100 50\n";
            }
        }
        else if (cmd == "iostats") {
            io_sim_.print_stats();
        }
        else if (cmd == "ioqueue") {
            io_sim_.print_queue_status();
        }
        else if (cmd == "buffer") {
            std::string subcmd;
            if (iss >> subcmd) {
                if (subcmd == "write") {
                    int data;
                    if (iss >> data) {
                        if (io_sim_.get_buffer().write(data, 1000)) {
                            std::cout << "✓ Dato " << data << " escrito en buffer\n";
                        } else {
                            std::cout << "✗ Buffer lleno, no se pudo escribir\n";
                        }
                    } else {
                        std::cout << "Uso: buffer write <dato>\n";
                    }
                }
                else if (subcmd == "read") {
                    int data;
                    if (io_sim_.get_buffer().read(data, 1000)) {
                        std::cout << "✓ Dato leído del buffer: " << data << "\n";
                    } else {
                        std::cout << "✗ Buffer vacío, no hay datos\n";
                    }
                }
                else if (subcmd == "status") {
                    io_sim_.get_buffer().print_status();
                }
                else {
                    std::cout << "Subcomandos: write <dato>, read, status\n";
                }
            } else {
                std::cout << "Uso: buffer <write|read|status>\n";
            }
        }

        // ========== COMANDOS DE MEMORIA PFF ==========
        else if (cmd == "pff") {
            std::string subcmd;
            if (iss >> subcmd) {
                if (subcmd == "init") {
                    int initial, min_f, max_f;
                    double upper, lower;
                    int window;

                    if (iss >> initial >> min_f >> max_f >> upper >> lower >> window) {
                        if (pff_memory_) delete pff_memory_;
                        pff_memory_ = new PFFMemory(initial, min_f, max_f,
                                                    upper, lower, window);
                    } else {
                        std::cout << "Uso: pff init <frames_iniciales> <min> <max> "
                                  << "<umbral_superior> <umbral_inferior> <ventana>\n";
                        std::cout << "     Ejemplo: pff init 3 2 5 0.5 0.1 10\n";
                    }
                }
                else if (subcmd == "run") {
                    if (!pff_memory_) {
                        std::cout << "⚠️  Primero inicializa PFF con 'pff init'\n";
                    } else {
                        std::vector<int> pages;
                        int p;
                        while (iss >> p) pages.push_back(p);

                        if (pages.empty()) {
                            std::cout << "Debes especificar al menos una página.\n";
                        } else {
                            std::cout << "\n--- Ejecutando PFF ---\n";
                            for (int page : pages) {
                                pff_memory_->access(page);
                            }
                            pff_memory_->print_state();
                            pff_memory_->print_stats();
                        }
                    }
                }
                else if (subcmd == "stats") {
                    if (!pff_memory_) {
                        std::cout << "⚠️  Primero inicializa PFF con 'pff init'\n";
                    } else {
                        pff_memory_->print_stats();
                    }
                }
                else if (subcmd == "state") {
                    if (!pff_memory_) {
                        std::cout << "⚠️  Primero inicializa PFF con 'pff init'\n";
                    } else {
                        pff_memory_->print_state();
                    }
                }
                else {
                    std::cout << "Subcomandos PFF:\n";
                    std::cout << "  pff init <inicial> <min> <max> <upper> <lower> <ventana>\n";
                    std::cout << "  pff run <p1 p2 p3 ...>\n";
                    std::cout << "  pff stats\n";
                    std::cout << "  pff state\n";
                }
            } else {
                std::cout << "Uso: pff <init|run|stats|state>\n";
            }
        }
        else {
            std::cout << "Comando desconocido. Escribe 'help' para ver opciones.\n";
        }
    }
}
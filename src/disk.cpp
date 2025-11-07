#include "disk.h"
#include <iostream>
#include <algorithm>
#include <cmath>
#include <iomanip>

Disk::Disk(int cylinders) 
    : cylinders_(cylinders), head_position_(0), scan_direction_(true) {}

void Disk::set_head_position(int position) {
    if (position >= 0 && position < cylinders_) {
        head_position_ = position;
    }
}

void Disk::set_scan_direction(bool right) {
    scan_direction_ = right;
}

// 🔹 FCFS (First Come First Serve) - Atiende en orden de llegada
DiskStats Disk::fcfs(const std::vector<int>& requests) {
    DiskStats stats;
    stats.algo_name = "FCFS";
    stats.sequence.push_back(head_position_);
    
    int current = head_position_;
    for (int req : requests) {
        stats.sequence.push_back(req);
        current = req;
    }
    
    stats.total_movement = calculate_movement(stats.sequence);
    return stats;
}

// 🔹 SSTF (Shortest Seek Time First) - Atiende la solicitud más cercana
DiskStats Disk::sstf(const std::vector<int>& requests) {
    DiskStats stats;
    stats.algo_name = "SSTF";
    stats.sequence.push_back(head_position_);
    
    std::vector<int> remaining = requests;
    int current = head_position_;
    
    while (!remaining.empty()) {
        // Buscar la solicitud más cercana
        auto closest = std::min_element(remaining.begin(), remaining.end(),
            [current](int a, int b) {
                return std::abs(a - current) < std::abs(b - current);
            });
        
        current = *closest;
        stats.sequence.push_back(current);
        remaining.erase(closest);
    }
    
    stats.total_movement = calculate_movement(stats.sequence);
    return stats;
}

// 🔹 SCAN (Elevator Algorithm) - Va en una dirección hasta el final
DiskStats Disk::scan(const std::vector<int>& requests) {
    DiskStats stats;
    stats.algo_name = "SCAN";
    stats.sequence.push_back(head_position_);
    
    std::vector<int> left, right;
    
    // Separar solicitudes según la dirección
    for (int req : requests) {
        if (req < head_position_) {
            left.push_back(req);
        } else {
            right.push_back(req);
        }
    }
    
    // Ordenar
    std::sort(left.begin(), left.end(), std::greater<int>());
    std::sort(right.begin(), right.end());
    
    // Construir secuencia según dirección inicial
    if (scan_direction_) {  // Hacia la derecha
        for (int req : right) {
            stats.sequence.push_back(req);
        }
        if (!right.empty() && right.back() < cylinders_ - 1) {
            stats.sequence.push_back(cylinders_ - 1);
        }
        for (int req : left) {
            stats.sequence.push_back(req);
        }
    } else {  // Hacia la izquierda
        for (int req : left) {
            stats.sequence.push_back(req);
        }
        if (!left.empty() && left.back() > 0) {
            stats.sequence.push_back(0);
        }
        for (int req : right) {
            stats.sequence.push_back(req);
        }
    }
    
    stats.total_movement = calculate_movement(stats.sequence);
    return stats;
}

// 🔹 Calcula el movimiento total del cabezal
int Disk::calculate_movement(const std::vector<int>& sequence) {
    int total = 0;
    for (size_t i = 1; i < sequence.size(); ++i) {
        total += std::abs(sequence[i] - sequence[i-1]);
    }
    return total;
}

// 🔹 Ejecuta un algoritmo específico
DiskStats Disk::schedule(const std::vector<int>& requests, DiskAlgo algo) {
    switch (algo) {
        case DiskAlgo::FCFS:
            return fcfs(requests);
        case DiskAlgo::SSTF:
            return sstf(requests);
        case DiskAlgo::SCAN:
            return scan(requests);
        default:
            return fcfs(requests);
    }
}

// 🔹 Visualiza el movimiento del cabezal
void Disk::visualize_movement(const DiskStats& stats) {
    std::cout << "\nVisualizacion del movimiento - " << stats.algo_name << "\n";
    std::cout << "========================================\n";
    
    int max_cylinder = *std::max_element(stats.sequence.begin(), stats.sequence.end());
    int scale = std::max(1, max_cylinder / 50);  // Escala para no hacer líneas muy largas
    
    for (size_t i = 0; i < stats.sequence.size(); ++i) {
        int pos = stats.sequence[i];
        std::cout << std::setw(4) << i << " | ";
        
        // Dibujar línea hasta la posición
        for (int j = 0; j <= pos / scale; ++j) {
            std::cout << "█";
        }
        std::cout << " " << pos;
        
        // Mostrar movimiento desde posición anterior
        if (i > 0) {
            int movement = std::abs(pos - stats.sequence[i-1]);
            std::cout << " (+" << movement << ")";
        }
        std::cout << "\n";
    }
    
    std::cout << "========================================\n";
    std::cout << "Movimiento total: " << stats.total_movement << " cilindros\n";
}

// 🔹 Compara todos los algoritmos con las mismas solicitudes
void Disk::compare_algorithms(const std::vector<int>& requests) {
    std::cout << "\nCOMPARATIVA DE ALGORITMOS DE DISCO\n";
    std::cout << "========================================\n";
    std::cout << "Posicion inicial del cabezal: " << head_position_ << "\n";
    std::cout << "Solicitudes: ";
    for (int req : requests) std::cout << req << " ";
    std::cout << "\n========================================\n\n";
    
    // Ejecutar todos los algoritmos
    DiskStats fcfs_stats = schedule(requests, DiskAlgo::FCFS);
    DiskStats sstf_stats = schedule(requests, DiskAlgo::SSTF);
    DiskStats scan_stats = schedule(requests, DiskAlgo::SCAN);
    
    // Mostrar resultados
    std::cout << "RESULTADOS:\n\n";
    
    std::cout << "1️FCFS (First Come First Serve):\n";
    std::cout << "   Movimiento total: " << fcfs_stats.total_movement << " cilindros\n";
    std::cout << "   Secuencia: ";
    for (int pos : fcfs_stats.sequence) std::cout << pos << " → ";
    std::cout << "FIN\n\n";
    
    std::cout << "2️SSTF (Shortest Seek Time First):\n";
    std::cout << "   Movimiento total: " << sstf_stats.total_movement << " cilindros\n";
    std::cout << "   Secuencia: ";
    for (int pos : sstf_stats.sequence) std::cout << pos << " → ";
    std::cout << "FIN\n\n";
    
    std::cout << "SCAN (Elevator Algorithm):\n";
    std::cout << "   Movimiento total: " << scan_stats.total_movement << " cilindros\n";
    std::cout << "   Secuencia: ";
    for (int pos : scan_stats.sequence) std::cout << pos << " → ";
    std::cout << "FIN\n\n";
    
    // Determinar el mejor
    int min_movement = std::min({fcfs_stats.total_movement, 
                                  sstf_stats.total_movement, 
                                  scan_stats.total_movement});
    
    std::cout << "========================================\n";
    std::cout << "MEJOR ALGORITMO: ";
    if (min_movement == fcfs_stats.total_movement) std::cout << "FCFS";
    else if (min_movement == sstf_stats.total_movement) std::cout << "SSTF";
    else std::cout << "SCAN";
    std::cout << " (movimiento minimo: " << min_movement << " cilindros)\n";
    std::cout << "========================================\n";
    
    // Visualizaciones
    visualize_movement(fcfs_stats);
    visualize_movement(sstf_stats);
    visualize_movement(scan_stats);
}
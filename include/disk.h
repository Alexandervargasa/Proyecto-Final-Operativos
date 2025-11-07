#ifndef DISK_H
#define DISK_H

#include <vector>
#include <string>

// 🔹 Tipos de algoritmos de planificación de disco
enum class DiskAlgo {
    FCFS,    // First Come First Serve
    SSTF,    // Shortest Seek Time First
    SCAN     // Elevator Algorithm
};

// 🔹 Estructura para almacenar estadísticas de un algoritmo
struct DiskStats {
    std::string algo_name;
    int total_movement;
    std::vector<int> sequence;  // Secuencia de acceso
};

// 🔹 Clase principal de simulación de disco
class Disk {
public:
    // Constructor: recibe el número total de cilindros
    Disk(int cylinders);

    // Configura la posición inicial del cabezal
    void set_head_position(int position);

    // Establece la dirección inicial para SCAN (true = derecha, false = izquierda)
    void set_scan_direction(bool right);

    // Simula el acceso a una lista de cilindros con el algoritmo especificado
    DiskStats schedule(const std::vector<int>& requests, DiskAlgo algo);

    // Muestra una comparativa visual de todos los algoritmos
    void compare_algorithms(const std::vector<int>& requests);

    // Visualiza el movimiento del cabezal
    void visualize_movement(const DiskStats& stats);

private:
    int cylinders_;           // Número total de cilindros del disco
    int head_position_;       // Posición actual del cabezal
    bool scan_direction_;     // Dirección para SCAN (true = derecha)

    // Implementaciones de algoritmos
    DiskStats fcfs(const std::vector<int>& requests);
    DiskStats sstf(const std::vector<int>& requests);
    DiskStats scan(const std::vector<int>& requests);

    // Función auxiliar para calcular distancia total
    int calculate_movement(const std::vector<int>& sequence);
};

#endif // DISK_H
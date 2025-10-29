#ifndef MEMORY_H
#define MEMORY_H

#include <vector>
#include <deque>

// 🔹 Tipos de algoritmos de reemplazo de página
enum class PageAlgo {
    FIFO,
    LRU
};

// 🔹 Clase principal de simulación de memoria
class Memory {
public:
    // Constructor: recibe el número de marcos
    Memory(int frames);

    // Simula un acceso a una página
    bool access(int page);

    // Permite cambiar el algoritmo de reemplazo
    void set_algo(PageAlgo a);

    // Muestra estadísticas completas de la simulación
    void print_stats() const;

private:
    int frames_;                 // Cantidad de marcos de página
    PageAlgo algo_;              // Algoritmo activo (FIFO o LRU)
    std::deque<int> fifo_;       // Estructura auxiliar FIFO
    std::vector<int> pages_;     // Páginas cargadas actualmente

    // 📊 Estadísticas
    int total_accesses_;         // Total de accesos realizados
    int hits_;                   // Número de aciertos (páginas ya en memoria)
    int misses_;                 // Número de fallos (page faults)
};

#endif // MEMORY_H

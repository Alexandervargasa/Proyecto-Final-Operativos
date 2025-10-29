#include "memory.h"
#include <iostream>
#include <algorithm>
#include <iomanip> // Para formatear decimales en estadísticas

// 🔹 Constructor: inicializa marcos, algoritmo y contadores
Memory::Memory(int frames)
    : frames_(frames), algo_(PageAlgo::FIFO),
      total_accesses_(0), hits_(0), misses_(0) {}

// 🔹 Cambiar algoritmo (FIFO o LRU)
void Memory::set_algo(PageAlgo a) {
    algo_ = a;
}

// 🔹 Acceso a una página simulada
bool Memory::access(int page) {
    total_accesses_++;
    std::cout << "Accessing page " << page << " ... ";

    // Si la página ya está cargada → HIT
    if (std::find(pages_.begin(), pages_.end(), page) != pages_.end()) {
        std::cout << "✅ HIT (already in memory)\n";
        hits_++;
        return true;
    }

    // Si no está cargada → MISS
    std::cout << "❌ MISS (page fault)\n";
    misses_++;

    // Si hay espacio libre, solo agrega
    if ((int)pages_.size() < frames_) {
        pages_.push_back(page);
    } else {
        // Si no hay espacio, aplica el algoritmo de reemplazo
        if (algo_ == PageAlgo::FIFO) {
            std::cout << "🔄 Replacing oldest page " << pages_.front() << " (FIFO)\n";
            pages_.erase(pages_.begin());
        } else {
            std::cout << "🔄 Replacing least recently used page (LRU)\n";
            pages_.erase(pages_.begin());
        }
        pages_.push_back(page);
    }
    return false;
}

// 🔹 Mostrar estadísticas acumuladas
void Memory::print_stats() const {
    double hit_rate = total_accesses_ ? (100.0 * hits_ / total_accesses_) : 0.0;

    std::cout << "\n📊 [Estadísticas de Memoria]\n";
    std::cout << "----------------------------------------\n";
    std::cout << "  Accesos totales : " << total_accesses_ << "\n";
    std::cout << "  Hits            : " << hits_ << "\n";
    std::cout << "  Misses          : " << misses_ << "\n";
    std::cout << "  Tasa de aciertos: " << std::fixed << std::setprecision(2)
              << hit_rate << "%\n";
    std::cout << "----------------------------------------\n";
}

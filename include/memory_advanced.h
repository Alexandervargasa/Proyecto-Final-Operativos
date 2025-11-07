#ifndef MEMORY_ADVANCED_H
#define MEMORY_ADVANCED_H

#include <vector>
#include <unordered_map>
#include <chrono>
#include <string>

// Estadísticas de PFF
struct PFFStats {
    int total_accesses;
    int page_faults;
    int frame_adjustments;  // Cuántas veces se ajustó el número de frames
    int min_frames_used;
    int max_frames_used;
    double avg_frames_used;
    double fault_rate;
    std::vector<int> frame_history;  // Historial de frames usados
};

// Implementación de Page Fault Frequency (PFF)
class PFFMemory {
private:
    // Configuración de PFF
    double upper_threshold_;    // Umbral superior de tasa de fallos
    double lower_threshold_;    // Umbral inferior de tasa de fallos
    int time_window_;          // Ventana de tiempo para calcular tasa

    // Estado actual
    std::vector<int> frames_;  // Frames actuales
    int max_frames_;           // Máximo de frames permitidos
    int min_frames_;           // Mínimo de frames permitidos
    int current_frames_;       // Frames actualmente asignados

    // Tracking de páginas
    std::unordered_map<int, int> page_table_;  // página -> frame
    std::unordered_map<int, std::chrono::steady_clock::time_point> last_access_;

    // Estadísticas
    int total_accesses_;
    int page_faults_;
    int recent_faults_;        // Fallos en ventana actual
    int recent_accesses_;      // Accesos en ventana actual
    std::chrono::steady_clock::time_point window_start_;
    std::vector<int> frame_history_;
    int frame_adjustments_;

    // Métodos internos
    void check_and_adjust_frames();
    void increase_frames();
    void decrease_frames();
    int find_victim_page();
    double calculate_fault_rate() const;
    void reset_window();

public:
    PFFMemory(int initial_frames, int min_frames, int max_frames,
             double upper_threshold = 0.5, double lower_threshold = 0.1,
             int time_window_accesses = 10);

    bool access(int page);
    void print_state() const;
    PFFStats get_stats() const;
    void print_stats() const;

    int get_current_frames() const { return current_frames_; }
    double get_current_fault_rate() const { return calculate_fault_rate(); }
};

#endif // MEMORY_ADVANCED_H
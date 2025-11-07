#include "memory_advanced.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <numeric>

PFFMemory::PFFMemory(int initial_frames, int min_frames, int max_frames,
                     double upper_threshold, double lower_threshold,
                     int time_window_accesses)
    : current_frames_(initial_frames),
      min_frames_(min_frames),
      max_frames_(max_frames),
      upper_threshold_(upper_threshold),
      lower_threshold_(lower_threshold),
      time_window_(time_window_accesses),
      total_accesses_(0),
      page_faults_(0),
      recent_faults_(0),
      recent_accesses_(0),
      frame_adjustments_(0) {
    
    frames_.resize(max_frames_, -1);
    window_start_ = std::chrono::steady_clock::now();
    frame_history_.push_back(current_frames_);
    
    std::cout << "PFF Memory inicializado:\n";
    std::cout << "  Frames iniciales: " << initial_frames << "\n";
    std::cout << "  Rango: [" << min_frames_ << ", " << max_frames_ << "]\n";
    std::cout << "  Umbrales: [" << lower_threshold_ << ", " 
              << upper_threshold_ << "]\n";
    std::cout << "  Ventana: " << time_window_ << " accesos\n\n";
}

bool PFFMemory::access(int page) {
    total_accesses_++;
    recent_accesses_++;
    
    auto now = std::chrono::steady_clock::now();
    last_access_[page] = now;
    
    // Verificar si la página está en memoria
    if (page_table_.find(page) != page_table_.end()) {
        // HIT
        int frame = page_table_[page];
        std::cout << "  [" << std::setw(3) << total_accesses_ << "] "
                  << "Pagina " << std::setw(2) << page << " -> Frame "
                  << std::setw(2) << frame << " ✓ HIT\n";
        
        check_and_adjust_frames();
        return true;
    }
    
    // PAGE FAULT
    page_faults_++;
    recent_faults_++;
    
    // Buscar frame libre
    int target_frame = -1;
    for (int i = 0; i < current_frames_; i++) {
        if (frames_[i] == -1) {
            target_frame = i;
            break;
        }
    }
    
    // Si no hay frame libre, reemplazar
    if (target_frame == -1) {
        int victim_page = find_victim_page();
        target_frame = page_table_[victim_page];
        page_table_.erase(victim_page);
        
        std::cout << "  [" << std::setw(3) << total_accesses_ << "] "
                  << "Pagina " << std::setw(2) << page << " -> Frame "
                  << std::setw(2) << target_frame 
                  << " ✗ FAULT (reemplaza P" << victim_page << ")\n";
    } else {
        std::cout << "  [" << std::setw(3) << total_accesses_ << "] "
                  << "Página " << std::setw(2) << page << " -> Frame " 
                  << std::setw(2) << target_frame << " ✗ FAULT (nuevo)\n";
    }
    
    frames_[target_frame] = page;
    page_table_[page] = target_frame;
    
    // Verificar si necesitamos ajustar frames
    check_and_adjust_frames();
    
    return false;
}

void PFFMemory::check_and_adjust_frames() {
    // Verificar ventana de tiempo
    if (recent_accesses_ >= time_window_) {
        double fault_rate = calculate_fault_rate();
        
        std::cout << "    [PFF Check] Tasa de fallos: " 
                  << std::fixed << std::setprecision(3) << fault_rate
                  << " (Umbral: [" << lower_threshold_ << ", " 
                  << upper_threshold_ << "])\n";
        
        if (fault_rate > upper_threshold_) {
            increase_frames();
        } else if (fault_rate < lower_threshold_) {
            decrease_frames();
        }
        
        reset_window();
    }
}

void PFFMemory::increase_frames() {
    if (current_frames_ >= max_frames_) {
        std::cout << "    [PFF] No se pueden asignar más frames (max=" 
                  << max_frames_ << ")\n";
        return;
    }
    
    current_frames_++;
    frame_adjustments_++;
    frame_history_.push_back(current_frames_);
    
    std::cout << "    [PFF] ↑ Incrementando frames: " << (current_frames_ - 1)
              << " -> " << current_frames_ << "\n";
}

void PFFMemory::decrease_frames() {
    if (current_frames_ <= min_frames_) {
        std::cout << "    [PFF] No se pueden reducir más frames (min=" 
                  << min_frames_ << ")\n";
        return;
    }
    
    // Verificar si hay páginas en el frame que vamos a liberar
    int frame_to_free = current_frames_ - 1;
    if (frames_[frame_to_free] != -1) {
        int page = frames_[frame_to_free];
        page_table_.erase(page);
        frames_[frame_to_free] = -1;
        std::cout << "    [PFF] Liberando página " << page 
                  << " del frame " << frame_to_free << "\n";
    }
    
    current_frames_--;
    frame_adjustments_++;
    frame_history_.push_back(current_frames_);
    
    std::cout << "    [PFF] ↓ Reduciendo frames: " << (current_frames_ + 1)
              << " -> " << current_frames_ << "\n";
}

int PFFMemory::find_victim_page() {
    // Usar LRU para encontrar víctima
    int victim = -1;
    auto oldest_time = std::chrono::steady_clock::now();
    
    for (const auto& entry : page_table_) {
        int page = entry.first;
        auto access_time = last_access_[page];
        
        if (access_time < oldest_time) {
            oldest_time = access_time;
            victim = page;
        }
    }
    
    return victim;
}

double PFFMemory::calculate_fault_rate() const {
    if (recent_accesses_ == 0) return 0.0;
    return static_cast<double>(recent_faults_) / recent_accesses_;
}

void PFFMemory::reset_window() {
    recent_accesses_ = 0;
    recent_faults_ = 0;
    window_start_ = std::chrono::steady_clock::now();
}

void PFFMemory::print_state() const {
    std::cout << "\n--- Estado de Memoria PFF ---\n";
    std::cout << "Frames actuales: " << current_frames_ << "/" << max_frames_ << "\n";
    std::cout << "Paginas en memoria: " << page_table_.size() << "\n";
    std::cout << "Tasa de fallos actual: " << std::fixed << std::setprecision(3)
              << calculate_fault_rate() << "\n";
    
    std::cout << "Frames: [";
    for (int i = 0; i < current_frames_; i++) {
        if (i > 0) std::cout << ", ";
        if (frames_[i] == -1) {
            std::cout << "  ";
        } else {
            std::cout << std::setw(2) << frames_[i];
        }
    }
    std::cout << "]\n";
    std::cout << "-----------------------------\n";
}

PFFStats PFFMemory::get_stats() const {
    PFFStats stats;
    stats.total_accesses = total_accesses_;
    stats.page_faults = page_faults_;
    stats.frame_adjustments = frame_adjustments_;
    stats.frame_history = frame_history_;
    
    if (!frame_history_.empty()) {
        stats.min_frames_used = *std::min_element(frame_history_.begin(), 
                                                   frame_history_.end());
        stats.max_frames_used = *std::max_element(frame_history_.begin(), 
                                                   frame_history_.end());
        stats.avg_frames_used = std::accumulate(frame_history_.begin(), 
                                                frame_history_.end(), 0.0) 
                               / frame_history_.size();
    } else {
        stats.min_frames_used = current_frames_;
        stats.max_frames_used = current_frames_;
        stats.avg_frames_used = current_frames_;
    }
    
    stats.fault_rate = (total_accesses_ > 0) 
                      ? static_cast<double>(page_faults_) / total_accesses_ 
                      : 0.0;
    
    return stats;
}

void PFFMemory::print_stats() const {
    PFFStats stats = get_stats();
    
    std::cout << "\n========== Estadisticas PFF ==========\n";
    std::cout << "Total de accesos: " << stats.total_accesses << "\n";
    std::cout << "Page Faults: " << stats.page_faults << "\n";
    std::cout << "Tasa de fallos: " << std::fixed << std::setprecision(3)
              << (stats.fault_rate * 100) << "%\n\n";
    
    std::cout << "Ajustes de frames: " << stats.frame_adjustments << "\n";
    std::cout << "Frames minimos: " << stats.min_frames_used << "\n";
    std::cout << "Frames maximos: " << stats.max_frames_used << "\n";
    std::cout << "Frames promedio: " << std::setprecision(2) 
              << stats.avg_frames_used << "\n";
    
    std::cout << "\nHistorial de frames:\n";
    std::cout << "  ";
    for (size_t i = 0; i < stats.frame_history.size(); i++) {
        if (i > 0) std::cout << " -> ";
        std::cout << stats.frame_history[i];
        if ((i + 1) % 10 == 0) std::cout << "\n  ";
    }
    std::cout << "\n======================================\n";
}
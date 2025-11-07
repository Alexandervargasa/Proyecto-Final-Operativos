#ifndef IO_H
#define IO_H

#include <vector>
#include <queue>
#include <string>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <chrono>

// Estructura para representar un trabajo de I/O
struct IOJob {
    int job_id;
    std::string device_name;
    int priority;          // Mayor número = mayor prioridad
    int data_size;         // Tamaño en KB
    int latency_ms;        // Latencia simulada en milisegundos
    std::chrono::steady_clock::time_point arrival_time;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point completion_time;
};

// Estadísticas de I/O
struct IOStats {
    int total_jobs;
    int completed_jobs;
    double avg_wait_time_ms;
    double avg_turnaround_ms;
    double total_latency_ms;
};

// Buffer compartido para I/O
class SharedBuffer {
private:
    std::vector<int> buffer_;
    size_t capacity_;
    size_t head_;
    size_t tail_;
    size_t count_;

    mutable std::mutex mtx_;  // Agregar mutable aquí también
    std::condition_variable cv_not_full_;
    std::condition_variable cv_not_empty_;

    std::atomic<int> total_writes_;
    std::atomic<int> total_reads_;

public:
    SharedBuffer(size_t capacity);

    bool write(int data, int timeout_ms = 1000);
    bool read(int& data, int timeout_ms = 1000);

    size_t size() const { return count_; }
    size_t capacity() const { return capacity_; }
    bool is_empty() const { return count_ == 0; }
    bool is_full() const { return count_ == capacity_; }

    int get_total_writes() const { return total_writes_; }
    int get_total_reads() const { return total_reads_; }

    void print_status() const;
};

// Simulador de dispositivos I/O
class IOSimulator {
private:
    // Cola de prioridad para trabajos pendientes
    std::vector<IOJob> pending_jobs_;
    std::vector<IOJob> completed_jobs_;

    std::mutex queue_mtx_;
    std::condition_variable cv_job_available_;

    std::atomic<bool> running_;
    std::atomic<int> next_job_id_;

    std::vector<std::thread> device_threads_;
    int num_devices_;

    // Buffer compartido
    SharedBuffer shared_buffer_;

    void device_worker(int device_id);
    IOJob* get_next_job();
    void simulate_device_latency(const IOJob& job);

public:
    IOSimulator(int num_devices = 2, size_t buffer_size = 10);
    ~IOSimulator();

    // Agregar trabajos al simulador
    void submit_job(const std::string& device_name, int priority,
                   int data_size, int latency_ms);

    // Control de simulación
    void start();
    void stop();

    // Estadísticas
    IOStats get_stats() const;
    void print_stats() const;

    void print_queue_status();

    void print_queue_status() const;

    // Acceso al buffer compartido
    SharedBuffer& get_buffer() { return shared_buffer_; }
};

#endif // IO_H//
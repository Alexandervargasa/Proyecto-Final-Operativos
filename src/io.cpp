#include "io.h"
#include <iostream>
#include <iomanip>
#include <algorithm>

// ============ SharedBuffer Implementation ============

SharedBuffer::SharedBuffer(size_t capacity)
    : capacity_(capacity), head_(0), tail_(0), count_(0),
      total_writes_(0), total_reads_(0) {
    buffer_.resize(capacity);
}

bool SharedBuffer::write(int data, int timeout_ms) {
    std::unique_lock<std::mutex> lock(mtx_);

    if (!cv_not_full_.wait_for(lock, std::chrono::milliseconds(timeout_ms),
                                [this] { return count_ < capacity_; })) {
        return false; // Timeout
    }

    buffer_[tail_] = data;
    tail_ = (tail_ + 1) % capacity_;
    count_++;
    total_writes_++;

    cv_not_empty_.notify_one();
    return true;
}

bool SharedBuffer::read(int& data, int timeout_ms) {
    std::unique_lock<std::mutex> lock(mtx_);

    if (!cv_not_empty_.wait_for(lock, std::chrono::milliseconds(timeout_ms),
                                 [this] { return count_ > 0; })) {
        return false; // Timeout
    }

    data = buffer_[head_];
    head_ = (head_ + 1) % capacity_;
    count_--;
    total_reads_++;

    cv_not_full_.notify_one();
    return true;
}

void SharedBuffer::print_status() const {
    std::cout << "Buffer Status:\n";
    std::cout << "  Capacity: " << capacity_ << "\n";
    std::cout << "  Current Size: " << count_ << "\n";
    std::cout << "  Total Writes: " << total_writes_ << "\n";
    std::cout << "  Total Reads: " << total_reads_ << "\n";
    std::cout << "  Utilization: "
              << std::fixed << std::setprecision(1)
              << (100.0 * count_ / capacity_) << "%\n";
}

// ============ IOSimulator Implementation ============

IOSimulator::IOSimulator(int num_devices, size_t buffer_size)
    : num_devices_(num_devices), shared_buffer_(buffer_size),
      running_(false), next_job_id_(1) {
}

IOSimulator::~IOSimulator() {
    stop();
}

void IOSimulator::start() {
    if (running_) return;

    running_ = true;

    for (int i = 0; i < num_devices_; i++) {
        device_threads_.emplace_back(&IOSimulator::device_worker, this, i);
    }

    std::cout << "✓ I/O Simulator iniciado con " << num_devices_
              << " dispositivos\n";
}

void IOSimulator::stop() {
    if (!running_) return;

    running_ = false;
    cv_job_available_.notify_all();

    for (auto& t : device_threads_) {
        if (t.joinable()) {
            t.join();
        }
    }

    device_threads_.clear();
    std::cout << "✓ I/O Simulator detenido\n";
}

void IOSimulator::submit_job(const std::string& device_name, int priority,
                             int data_size, int latency_ms) {
    IOJob job;
    job.job_id = next_job_id_++;
    job.device_name = device_name;
    job.priority = priority;
    job.data_size = data_size;
    job.latency_ms = latency_ms;
    job.arrival_time = std::chrono::steady_clock::now();

    {
        std::lock_guard<std::mutex> lock(queue_mtx_);
        pending_jobs_.push_back(job);

        // Ordenar por prioridad (mayor primero)
        std::sort(pending_jobs_.begin(), pending_jobs_.end(),
                  [](const IOJob& a, const IOJob& b) {
                      return a.priority > b.priority;
                  });
    }

    cv_job_available_.notify_one();

    std::cout << "→ Job #" << job.job_id << " agregado: "
              << device_name << " (Pri=" << priority
              << ", Size=" << data_size << "KB, Lat="
              << latency_ms << "ms)\n";
}

IOJob* IOSimulator::get_next_job() {
    std::unique_lock<std::mutex> lock(queue_mtx_);

    cv_job_available_.wait(lock, [this] {
        return !pending_jobs_.empty() || !running_;
    });

    if (!running_ || pending_jobs_.empty()) {
        return nullptr;
    }

    // Retornar el trabajo de mayor prioridad (ya está ordenado)
    IOJob job = pending_jobs_.front();
    pending_jobs_.erase(pending_jobs_.begin());

    // Moverlo a la lista de trabajos activos (temporal)
    static thread_local IOJob current_job;
    current_job = job;
    current_job.start_time = std::chrono::steady_clock::now();

    return &current_job;
}

void IOSimulator::simulate_device_latency(const IOJob& job) {
    // Simular latencia del dispositivo
    std::this_thread::sleep_for(std::chrono::milliseconds(job.latency_ms));

    // Escribir datos al buffer compartido (simulado)
    for (int i = 0; i < job.data_size / 10; i++) {
        shared_buffer_.write(job.job_id * 100 + i, 500);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

void IOSimulator::device_worker(int device_id) {
    while (running_) {
        IOJob* job = get_next_job();

        if (!job) break;

        std::cout << "  [Device " << device_id << "] Procesando Job #"
                  << job->job_id << " (" << job->device_name << ")\n";

        // Simular trabajo del dispositivo
        simulate_device_latency(*job);

        job->completion_time = std::chrono::steady_clock::now();

        // Calcular tiempos
        auto wait_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            job->start_time - job->arrival_time).count();
        auto turnaround_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            job->completion_time - job->arrival_time).count();

        std::cout << "  [Device " << device_id << "] Job #" << job->job_id
                  << " completado (Wait=" << wait_time << "ms, Total="
                  << turnaround_time << "ms)\n";

        {
            std::lock_guard<std::mutex> lock(queue_mtx_);
            completed_jobs_.push_back(*job);
        }
    }
}

IOStats IOSimulator::get_stats() const {
    IOStats stats;
    stats.total_jobs = next_job_id_ - 1;
    stats.completed_jobs = completed_jobs_.size();

    if (completed_jobs_.empty()) {
        stats.avg_wait_time_ms = 0;
        stats.avg_turnaround_ms = 0;
        stats.total_latency_ms = 0;
        return stats;
    }

    double total_wait = 0;
    double total_turnaround = 0;
    double total_latency = 0;

    for (const auto& job : completed_jobs_) {
        auto wait = std::chrono::duration_cast<std::chrono::milliseconds>(
            job.start_time - job.arrival_time).count();
        auto turnaround = std::chrono::duration_cast<std::chrono::milliseconds>(
            job.completion_time - job.arrival_time).count();

        total_wait += wait;
        total_turnaround += turnaround;
        total_latency += job.latency_ms;
    }

    stats.avg_wait_time_ms = total_wait / completed_jobs_.size();
    stats.avg_turnaround_ms = total_turnaround / completed_jobs_.size();
    stats.total_latency_ms = total_latency;

    return stats;
}

void IOSimulator::print_stats() const {
    IOStats stats = get_stats();

    std::cout << "\n========== I/O Statistics ==========\n";
    std::cout << "Total Jobs Submitted: " << stats.total_jobs << "\n";
    std::cout << "Completed Jobs: " << stats.completed_jobs << "\n";
    std::cout << "Pending Jobs: " << pending_jobs_.size() << "\n";

    if (stats.completed_jobs > 0) {
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Average Wait Time: " << stats.avg_wait_time_ms << " ms\n";
        std::cout << "Average Turnaround: " << stats.avg_turnaround_ms << " ms\n";
        std::cout << "Total Simulated Latency: " << stats.total_latency_ms << " ms\n";
    }

    std::cout << "\n";
    shared_buffer_.print_status();
    std::cout << "====================================\n";
}

void IOSimulator::print_queue_status(){
    std::lock_guard<std::mutex> lock(queue_mtx_);

    std::cout << "\n--- Pending I/O Jobs (" << pending_jobs_.size() << ") ---\n";
    for (const auto& job : pending_jobs_) {
        std::cout << "  Job #" << job.job_id << ": " << job.device_name
                  << " (Pri=" << job.priority << ", "
                  << job.data_size << "KB, "
                  << job.latency_ms << "ms)\n";
    }
    std::cout << "-------------------------------\n";
}
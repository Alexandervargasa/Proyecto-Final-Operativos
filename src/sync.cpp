#include "sync.h"
#include "process.h"
#include <thread>
#include <iostream>
#include <iomanip>
#include <random>

// ============================================================================
// SEMÁFORO
// ============================================================================

Semaphore::Semaphore(int count) : count_(count) {}

void Semaphore::wait() {
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this] { return count_ > 0; });
    --count_;
}

void Semaphore::signal() {
    std::lock_guard<std::mutex> lock(mutex_);
    ++count_;
    cv_.notify_one();
}

int Semaphore::get_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return count_;
}

// ============================================================================
// BUFFER COMPARTIDO (Productor-Consumidor)
// ============================================================================

BoundedBuffer::BoundedBuffer(int capacity) 
    : capacity_(capacity), produced_count_(0), consumed_count_(0) {}

void BoundedBuffer::produce(int item) {
    std::unique_lock<std::mutex> lock(mutex_);
    not_full_.wait(lock, [this] { return buffer_.size() < static_cast<size_t>(capacity_); });
    buffer_.push(item);
    produced_count_++;
    not_empty_.notify_one();
}

int BoundedBuffer::consume() {
    std::unique_lock<std::mutex> lock(mutex_);
    not_empty_.wait(lock, [this] { return !buffer_.empty(); });
    int item = buffer_.front();
    buffer_.pop();
    consumed_count_++;
    not_full_.notify_one();
    return item;
}

void BoundedBuffer::print_status() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::cout << "Buffer: [";
    std::queue<int> temp = buffer_;
    while (!temp.empty()) {
        std::cout << temp.front();
        temp.pop();
        if (!temp.empty()) std::cout << ", ";
    }
    std::cout << "] (" << buffer_.size() << "/" << capacity_ << ")\n";
}

bool BoundedBuffer::is_full() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return buffer_.size() >= static_cast<size_t>(capacity_);
}

bool BoundedBuffer::is_empty() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return buffer_.empty();
}

int BoundedBuffer::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int>(buffer_.size());
}

// ============================================================================
// LECTORES-ESCRITORES
// ============================================================================

ReadersWriters::ReadersWriters() : readers_(0), writer_active_(false) {}

void ReadersWriters::start_read() {
    std::unique_lock<std::mutex> lock(mutex_);
    can_read_.wait(lock, [this] { return !writer_active_; });
    ++readers_;
}

void ReadersWriters::end_read() {
    std::unique_lock<std::mutex> lock(mutex_);
    --readers_;
    if (readers_ == 0) {
        can_write_.notify_one();
    }
}

void ReadersWriters::start_write() {
    std::unique_lock<std::mutex> lock(mutex_);
    can_write_.wait(lock, [this] { return readers_ == 0 && !writer_active_; });
    writer_active_ = true;
}

void ReadersWriters::end_write() {
    std::unique_lock<std::mutex> lock(mutex_);
    writer_active_ = false;
    can_write_.notify_one();
    can_read_.notify_all();
}

void ReadersWriters::print_status() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::cout << "Lectores activos: " << readers_ 
              << ", Escritor activo: " << (writer_active_ ? "Sí" : "No") << "\n";
}

// ============================================================================
// CENA DE LOS FILÓSOFOS
// ============================================================================

std::string state_to_string(PhilosopherState state) {
    switch (state) {
        case PhilosopherState::THINKING: return "PENSANDO";
        case PhilosopherState::HUNGRY:   return "HAMBRIENTO";
        case PhilosopherState::EATING:   return "COMIENDO";
        default: return "DESCONOCIDO";
    }
}

DiningPhilosophers::DiningPhilosophers(int num_philosophers)
    : num_philosophers_(num_philosophers), running_(false) {
    state_.resize(num_philosophers_, PhilosopherState::THINKING);
    
    // Inicializar mutex de tenedores con unique_ptr
    for (int i = 0; i < num_philosophers_; ++i) {
        forks_.push_back(std::make_unique<std::mutex>());
    }
    
    eat_count_.resize(num_philosophers_, 0);
    think_count_.resize(num_philosophers_, 0);
}

DiningPhilosophers::~DiningPhilosophers() {
    stop_simulation();
}

int DiningPhilosophers::left_fork(int id) const {
    return id;
}

int DiningPhilosophers::right_fork(int id) const {
    return (id + 1) % num_philosophers_;
}

bool DiningPhilosophers::try_pick_forks(int id) {
    int left = left_fork(id);
    int right = right_fork(id);

    // Evitar deadlock: el último filósofo intenta tomar en orden inverso
    if (id == num_philosophers_ - 1) {
        std::swap(left, right);
    }

    if (forks_[left]->try_lock()) {
        if (forks_[right]->try_lock()) {
            return true;
        }
        forks_[left]->unlock();
    }
    return false;
}

void DiningPhilosophers::put_down_forks(int id) {
    int left = left_fork(id);
    int right = right_fork(id);
    forks_[left]->unlock();
    forks_[right]->unlock();
}

void DiningPhilosophers::philosopher_routine(int id) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> think_time(100, 500);
    std::uniform_int_distribution<> eat_time(200, 600);
    
    while (running_) {
        // PENSAR
        {
            std::lock_guard<std::mutex> lock(print_mutex_);
            state_[id] = PhilosopherState::THINKING;
            think_count_[id]++;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(think_time(gen)));
        
        // HAMBRIENTO
        {
            std::lock_guard<std::mutex> lock(print_mutex_);
            state_[id] = PhilosopherState::HUNGRY;
        }
        
        // Intentar tomar tenedores
        while (running_ && !try_pick_forks(id)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        
        if (!running_) break;
        
        // COMER
        {
            std::lock_guard<std::mutex> lock(print_mutex_);
            state_[id] = PhilosopherState::EATING;
            eat_count_[id]++;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(eat_time(gen)));
        
        // Soltar tenedores
        put_down_forks(id);
    }
}

void DiningPhilosophers::start_simulation(int seconds) {
    running_ = true;
    
    std::cout << "\nINICIANDO CENA DE LOS FILOSOFOS\n";
    std::cout << "========================================\n";
    std::cout << "Numero de filosofos: " << num_philosophers_ << "\n";
    std::cout << "Duracion: " << seconds << " segundos\n";
    std::cout << "========================================\n\n";
    
    // Crear hilos de filósofos
    for (int i = 0; i < num_philosophers_; ++i) {
        philosophers_.emplace_back(&DiningPhilosophers::philosopher_routine, this, i);
    }
    
    // Mostrar estado periódicamente
    auto start_time = std::chrono::steady_clock::now();
    while (running_) {
        auto current_time = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            current_time - start_time).count();
        
        if (elapsed >= seconds) {
            break;
        }
        
        print_state();
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
    
    stop_simulation();
}

void DiningPhilosophers::stop_simulation() {
    if (!running_) return;
    
    running_ = false;
    
    // Esperar a que todos los filósofos terminen
    for (auto& thread : philosophers_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    philosophers_.clear();
    
    std::cout << "\n========================================\n";
    std::cout << "SIMULACION TERMINADA\n";
    std::cout << "========================================\n\n";
    print_statistics();
}

void DiningPhilosophers::print_state() const {
    std::lock_guard<std::mutex> lock(print_mutex_);
    std::cout << "\r";  // Retorno de carro para sobrescribir
    for (int i = 0; i < num_philosophers_; ++i) {
        std::cout << "F" << i << ": " << state_to_string(state_[i]) << " | ";
    }
    std::cout << std::flush;
}

void DiningPhilosophers::print_statistics() const {
    std::lock_guard<std::mutex> lock(print_mutex_);
    std::cout << "ESTADISTICAS FINALES:\n";
    std::cout << "========================================\n";
    std::cout << std::setw(12) << "Filosofo"
              << std::setw(15) << "Veces comio"
              << std::setw(15) << "Veces penso" << "\n";
    std::cout << "----------------------------------------\n";
    
    int total_eats = 0;
    int total_thinks = 0;
    
    for (int i = 0; i < num_philosophers_; ++i) {
        std::cout << std::setw(12) << ("F" + std::to_string(i))
                  << std::setw(15) << eat_count_[i]
                  << std::setw(15) << think_count_[i] << "\n";
        total_eats += eat_count_[i];
        total_thinks += think_count_[i];
    }
    
    std::cout << "----------------------------------------\n";
    std::cout << std::setw(12) << "TOTAL"
              << std::setw(15) << total_eats
              << std::setw(15) << total_thinks << "\n";
    std::cout << "========================================\n";
}

// ============================================================================
// SIMULADOR PRODUCTOR-CONSUMIDOR
// ============================================================================

ProducerConsumerSim::ProducerConsumerSim(int num_producers, int num_consumers, int buffer_size)
    : num_producers_(num_producers), num_consumers_(num_consumers), 
      buffer_(buffer_size), running_(false) {}

ProducerConsumerSim::~ProducerConsumerSim() {
    stop_simulation();
}

void ProducerConsumerSim::producer_routine(int id) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> item_dist(1, 100);
    std::uniform_int_distribution<> time_dist(100, 500);
    
    while (running_) {
        int item = item_dist(gen);
        buffer_.produce(item);
        std::cout << "🏭 Productor " << id << " produjo: " << item << "\n";
        buffer_.print_status();
        std::this_thread::sleep_for(std::chrono::milliseconds(time_dist(gen)));
    }
}

void ProducerConsumerSim::consumer_routine(int id) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> time_dist(100, 500);
    
    while (running_) {
        int item = buffer_.consume();
        std::cout << "🛒 Consumidor " << id << " consumio: " << item << "\n";
        buffer_.print_status();
        std::this_thread::sleep_for(std::chrono::milliseconds(time_dist(gen)));
    }
}

void ProducerConsumerSim::start_simulation(int seconds) {
    running_ = true;
    
    std::cout << "\n🏭 INICIANDO PRODUCTOR-CONSUMIDOR\n";
    std::cout << "========================================\n";
    std::cout << "Productores: " << num_producers_ << "\n";
    std::cout << "Consumidores: " << num_consumers_ << "\n";
    std::cout << "Size del buffer: " << buffer_.size() << "\n";
    std::cout << "Duracion: " << seconds << " segundos\n";
    std::cout << "========================================\n\n";
    
    // Crear productores
    for (int i = 0; i < num_producers_; ++i) {
        producers_.emplace_back(&ProducerConsumerSim::producer_routine, this, i);
    }
    
    // Crear consumidores
    for (int i = 0; i < num_consumers_; ++i) {
        consumers_.emplace_back(&ProducerConsumerSim::consumer_routine, this, i);
    }
    
    std::this_thread::sleep_for(std::chrono::seconds(seconds));
    stop_simulation();
}

void ProducerConsumerSim::stop_simulation() {
    if (!running_) return;
    
    running_ = false;
    
    for (auto& thread : producers_) {
        if (thread.joinable()) thread.join();
    }
    for (auto& thread : consumers_) {
        if (thread.joinable()) thread.join();
    }
    
    producers_.clear();
    consumers_.clear();
    
    std::cout << "\n🏁 SIMULACION TERMINADA\n";
    print_statistics();
}

void ProducerConsumerSim::print_statistics() const {
    std::cout << "\n📊 ESTADISTICAS FINALES:\n";
    std::cout << "========================================\n";
    buffer_.print_status();
    std::cout << "========================================\n";
}

// ============================================================================
// SIMULADOR LECTORES-ESCRITORES
// ============================================================================

ReadersWritersSim::ReadersWritersSim(int num_readers, int num_writers)
    : num_readers_(num_readers), num_writers_(num_writers), 
      running_(false), total_reads_(0), total_writes_(0) {}

ReadersWritersSim::~ReadersWritersSim() {
    stop_simulation();
}

void ReadersWritersSim::reader_routine(int id) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> time_dist(100, 300);
    
    while (running_) {
        rw_.start_read();
        std::cout << "📖 Lector " << id << " está LEYENDO\n";
        {
            std::lock_guard<std::mutex> lock(stats_mutex_);
            total_reads_++;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(time_dist(gen)));
        rw_.end_read();
        std::cout << "📖 Lector " << id << " termino de leer\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(time_dist(gen)));
    }
}

void ReadersWritersSim::writer_routine(int id) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> time_dist(200, 500);
    
    while (running_) {
        rw_.start_write();
        std::cout << "Escritor " << id << " está ESCRIBIENDO\n";
        {
            std::lock_guard<std::mutex> lock(stats_mutex_);
            total_writes_++;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(time_dist(gen)));
        rw_.end_write();
        std::cout << "Escritor " << id << " termino de escribir\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(time_dist(gen)));
    }
}

void ReadersWritersSim::start_simulation(int seconds) {
    running_ = true;
    
    std::cout << "\nINICIANDO LECTORES-ESCRITORES\n";
    std::cout << "========================================\n";
    std::cout << "Lectores: " << num_readers_ << "\n";
    std::cout << "Escritores: " << num_writers_ << "\n";
    std::cout << "Duracion: " << seconds << " segundos\n";
    std::cout << "========================================\n\n";
    
    // Crear lectores
    for (int i = 0; i < num_readers_; ++i) {
        readers_.emplace_back(&ReadersWritersSim::reader_routine, this, i);
    }
    
    // Crear escritores
    for (int i = 0; i < num_writers_; ++i) {
        writers_.emplace_back(&ReadersWritersSim::writer_routine, this, i);
    }
    
    std::this_thread::sleep_for(std::chrono::seconds(seconds));
    stop_simulation();
}

void ReadersWritersSim::stop_simulation() {
    if (!running_) return;
    
    running_ = false;
    
    for (auto& thread : readers_) {
        if (thread.joinable()) thread.join();
    }
    for (auto& thread : writers_) {
        if (thread.joinable()) thread.join();
    }
    
    readers_.clear();
    writers_.clear();
    
    std::cout << "\n🏁 SIMULACION TERMINADA\n";
    print_statistics();
}

void ReadersWritersSim::print_statistics() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    std::cout << "\n📊 ESTADISTICAS FINALES:\n";
    std::cout << "========================================\n";
    std::cout << "Total de lecturas: " << total_reads_ << "\n";
    std::cout << "Total de escrituras: " << total_writes_ << "\n";
    std::cout << "========================================\n";
}
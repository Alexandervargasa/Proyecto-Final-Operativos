#ifndef SYNC_H
#define SYNC_H

#include <mutex>
#include <condition_variable>
#include <vector>
#include <string>
#include <thread>
#include <queue>
#include <chrono>
#include <memory>

// 🔹 Semáforo simple (implementación basada en mutex y condition_variable)
class Semaphore {
public:
    explicit Semaphore(int count = 0);
    void wait();
    void signal();
    int get_count() const;

private:
    int count_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
};

// 🔹 Buffer compartido para Productor-Consumidor
class BoundedBuffer {
public:
    explicit BoundedBuffer(int capacity);
    void produce(int item);
    int consume();
    void print_status() const;
    bool is_full() const;
    bool is_empty() const;
    int size() const;

private:
    std::queue<int> buffer_;
    int capacity_;
    mutable std::mutex mutex_;
    std::condition_variable not_full_;
    std::condition_variable not_empty_;
    int produced_count_;
    int consumed_count_;
};

// 🔹 Monitor para el problema de Lectores-Escritores
class ReadersWriters {
public:
    ReadersWriters();
    void start_read();
    void end_read();
    void start_write();
    void end_write();
    void print_status() const;

private:
    int readers_;
    bool writer_active_;
    mutable std::mutex mutex_;
    std::condition_variable can_read_;
    std::condition_variable can_write_;
};

// 🔹 Estado de un filósofo
enum class PhilosopherState {
    THINKING,
    HUNGRY,
    EATING
};

std::string state_to_string(PhilosopherState state);

// 🔹 Solución al problema de la Cena de los Filósofos
class DiningPhilosophers {
public:
    explicit DiningPhilosophers(int num_philosophers = 5);
    ~DiningPhilosophers();
    
    // Inicia la simulación
    void start_simulation(int seconds);
    
    // Detiene la simulación
    void stop_simulation();
    
    // Muestra el estado actual
    void print_state() const;
    
    // Obtiene estadísticas
    void print_statistics() const;

private:
    int num_philosophers_;
    std::vector<PhilosopherState> state_;
    std::vector<std::unique_ptr<std::mutex>> forks_;  // Usar unique_ptr para mutex
    std::vector<int> eat_count_;
    std::vector<int> think_count_;
    mutable std::mutex print_mutex_;
    bool running_;
    std::vector<std::thread> philosophers_;
    
    // Función que ejecuta cada filósofo
    void philosopher_routine(int id);
    
    // Intenta tomar los tenedores
    bool try_pick_forks(int id);
    
    // Suelta los tenedores
    void put_down_forks(int id);
    
    // Obtiene los índices de los tenedores
    int left_fork(int id) const;
    int right_fork(int id) const;
};

// 🔹 Simulador de Productor-Consumidor
class ProducerConsumerSim {
public:
    ProducerConsumerSim(int num_producers, int num_consumers, int buffer_size);
    ~ProducerConsumerSim();
    
    void start_simulation(int seconds);
    void stop_simulation();
    void print_statistics() const;

private:
    int num_producers_;
    int num_consumers_;
    BoundedBuffer buffer_;
    bool running_;
    std::vector<std::thread> producers_;
    std::vector<std::thread> consumers_;
    
    void producer_routine(int id);
    void consumer_routine(int id);
};

// 🔹 Simulador de Lectores-Escritores
class ReadersWritersSim {
public:
    ReadersWritersSim(int num_readers, int num_writers);
    ~ReadersWritersSim();
    
    void start_simulation(int seconds);
    void stop_simulation();
    void print_statistics() const;

private:
    int num_readers_;
    int num_writers_;
    ReadersWriters rw_;
    bool running_;
    std::vector<std::thread> readers_;
    std::vector<std::thread> writers_;
    int total_reads_;
    int total_writes_;
    mutable std::mutex stats_mutex_;
    
    void reader_routine(int id);
    void writer_routine(int id);
};

#endif // SYNC_H
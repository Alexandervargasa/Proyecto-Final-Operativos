#include "scheduler.h"
#include <iostream>
#include <deque>
#include <algorithm>
#include <iomanip> // Para formatear salidas numéricas

Scheduler::Scheduler(int quantum) : quantum_(quantum) {}

void Scheduler::add_process(const Process &p) {
    queue_.push_back(p);
}

void Scheduler::run(SchedulerAlgo algo) {
    std::cout << "\n========================================\n";
    if (algo == SchedulerAlgo::RR)
        std::cout << "🔹 Starting Round Robin Scheduling (Quantum = " << quantum_ << ")\n";
    else
        std::cout << "🔹 Starting Shortest Job First Scheduling\n";
    std::cout << "========================================\n";

    int total_processes = queue_.size();
    int finished = 0;
    int total_time = 0;

    if (algo == SchedulerAlgo::RR) {
        std::deque<Process> q(queue_.begin(), queue_.end());
        int t = 0;
        while (!q.empty()) {
            Process p = q.front();
            q.pop_front();
            int run = std::min(quantum_, p.remaining);

            std::cout << "⏱️  CPU time " << t 
                      << ": Process " << p.pid 
                      << " running for " << run 
                      << " units (remaining " << p.remaining - run << ")\n";

            p.remaining -= run;
            t += run;

            if (p.remaining > 0)
                q.push_back(p);
            else {
                finished++;
                std::cout << "✅ Process " << p.pid << " finished at time " << t << "\n";
            }
        }
        total_time = t;
    } else {
        std::vector<Process> pool = queue_;
        int t = 0;
        while (!pool.empty()) {
            auto it = std::min_element(pool.begin(), pool.end(),
                [](const Process &a, const Process &b) { return a.burst < b.burst; });

            Process p = *it;
            pool.erase(it);

            std::cout << "⏱️  CPU time " << t 
                      << ": Process " << p.pid 
                      << " (burst " << p.burst << ") starts execution\n";

            t += p.burst;
            finished++;
            std::cout << "✅ Process " << p.pid << " finished at time " << t << "\n";
        }
        total_time = t;
    }

    std::cout << "----------------------------------------\n";
    std::cout << "📊 [Estadísticas de Planificación]\n";
    std::cout << "  Total de procesos    : " << total_processes << "\n";
    std::cout << "  Procesos completados : " << finished << "\n";
    std::cout << "  Tiempo total de CPU  : " << total_time << " unidades\n";
    std::cout << "----------------------------------------\n";
    std::cout << "✅ Scheduling completed (" 
              << (algo == SchedulerAlgo::RR ? "Round Robin" : "Shortest Job First") 
              << ")\n";
    std::cout << "========================================\n\n";
}

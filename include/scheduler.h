#pragma once
#include "process.h"
#include <vector>

enum class SchedulerAlgo { RR, SJF };

class Scheduler {
public:
    Scheduler(int quantum = 4);
    void add_process(const Process &p);
    void run(SchedulerAlgo algo);
private:
    int quantum_;
    std::vector<Process> queue_;
};

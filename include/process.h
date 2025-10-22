#pragma once
#include <string>

struct Process {
    int pid;
    std::string name;
    int arrival;
    int burst;
    int remaining;
    int priority;
};

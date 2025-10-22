#pragma once
#include <vector>
#include <deque>

enum class PageAlgo { FIFO, LRU };

class Memory {
public:
    Memory(int frames);
    bool access(int page);
    void set_algo(PageAlgo a);
private:
    int frames_;
    PageAlgo algo_;
    std::deque<int> fifo_;
    std::vector<int> pages_;
};

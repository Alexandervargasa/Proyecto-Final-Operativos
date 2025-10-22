#include "memory.h"
#include <iostream>
#include <algorithm>

Memory::Memory(int frames) : frames_(frames), algo_(PageAlgo::FIFO) {}

void Memory::set_algo(PageAlgo a) { algo_ = a; }

bool Memory::access(int page) {
    std::cout << "Accessing page " << page << " ... ";

    if (std::find(pages_.begin(), pages_.end(), page) != pages_.end()) {
        std::cout << "✅ HIT (already in memory)\n";
        return true;
    }

    std::cout << "❌ MISS (page fault)\n";
    if ((int)pages_.size() < frames_) {
        pages_.push_back(page);
    } else {
        if (algo_ == PageAlgo::FIFO) {
            std::cout << "🔄 Replacing oldest page " << pages_.front() << " (FIFO)\n";
            pages_.erase(pages_.begin());
        } else {
            std::cout << "🔄 Replacing least recently used page (LRU)\n";
            pages_.erase(pages_.begin());
        }
        pages_.push_back(page);
    }
    return false;
}

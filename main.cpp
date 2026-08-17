#include <iostream>
#include <thread>
#include <atomic>
#include <vector>

template <typename T, size_t Capacity>
class SpscQueue {
private:
    T buffer[Capacity];
    
    std::atomic<size_t> tail{0};
    std::atomic<size_t> head{0};

public:
    bool push(const T& item) {
        size_t current_tail = tail.load();
        size_t next_tail = (current_tail + 1) % Capacity;

        if (next_tail == head.load()) {
            return false;
        }

        buffer[current_tail] = item;

        tail.store(next_tail);

        return true;
    }

    bool pop(T& item) {
        size_t current_head = head.load();

        if (current_head == tail.load()) {
            return false;
        }

        item = buffer[current_head];

        size_t next_head = (current_head + 1) % Capacity;
        head.store(next_head);

        return true;
    }
};

int main() {
    SpscQueue<int, 1024> queue;
    const int total_messages = 1'000'000;

    std::thread producer([&queue, total_messages]() {
        for (int i = 1; i <= total_messages; ++i) {
            while (!queue.push(i)) {
                std::this_thread::yield(); 
            }
        }
    });

    std::thread consumer([&queue, total_messages]() {
        int expected = 1;
        
        while (expected <= total_messages) {
            int val;
            if (queue.pop(val)) {
                if (val != expected) {
                    std::cerr << "Error " << expected 
                              << ", read " << val << "\n";
                    std::exit(1);
                }
                expected++;
            } else {
                std::this_thread::yield(); 
            }
        }
    });

    producer.join();
    consumer.join();

    std::cout << "Success.\n";
    return 0;
}

#include "util/lock_free_spsc_queue.hpp"

#include <atomic>
#include <stdexcept>
#include <thread>

namespace {

void expect(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

} // namespace

void run_lock_free_queue_tests()
{
    {
        LockFreeSpscQueue<int, 4> queue;
        expect(queue.try_push(1), "first push should succeed");
        expect(queue.try_push(2), "second push should succeed");
        expect(queue.try_push(3), "third push should succeed");
        expect(!queue.try_push(4), "bounded queue should report full");

        int value = 0;
        expect(queue.try_pop(value) && value == 1, "first pop should preserve FIFO order");
        expect(queue.try_pop(value) && value == 2, "second pop should preserve FIFO order");
        expect(queue.try_pop(value) && value == 3, "third pop should preserve FIFO order");
        expect(!queue.try_pop(value), "empty queue should report no item");
    }

    {
        constexpr int item_count = 10000;
        LockFreeSpscQueue<int, 1024> queue;
        std::atomic<bool> producer_done{false};
        std::atomic<bool> order_ok{true};
        std::atomic<int> consumed{0};

        std::thread producer([&]() {
            for (int i = 1; i <= item_count; ++i) {
                while (!queue.try_push(i)) {
                    std::this_thread::yield();
                }
            }
            producer_done.store(true, std::memory_order_release);
        });

        std::thread consumer([&]() {
            int expected = 1;
            int value = 0;
            while (!producer_done.load(std::memory_order_acquire) || !queue.empty()) {
                if (queue.try_pop(value)) {
                    if (value != expected) {
                        order_ok.store(false, std::memory_order_release);
                    }
                    ++expected;
                    consumed.fetch_add(1, std::memory_order_relaxed);
                } else {
                    std::this_thread::yield();
                }
            }
        });

        producer.join();
        consumer.join();
        expect(order_ok.load(std::memory_order_acquire),
               "lock-free queue should preserve FIFO ordering");
        expect(consumed.load() == item_count, "SPSC queue should transfer all items");
    }
}

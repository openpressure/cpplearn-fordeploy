#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

namespace {

std::mutex cout_mutex;
std::mutex counter_mutex;
int shared_counter = 0;

void worker(int worker_id, int steps) {
    for (int step = 1; step <= steps; ++step) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50 + worker_id * 10));

        int current_value = 0;
        {
            std::lock_guard<std::mutex> lock(counter_mutex);
            current_value = ++shared_counter;
        }

        {
            std::lock_guard<std::mutex> lock(cout_mutex);
            std::cout << "worker " << worker_id << " finished step " << step
                      << "/" << steps << ", shared_counter=" << current_value
                      << ", thread_id=" << std::this_thread::get_id() << '\n';
        }
    }
}

}  // namespace

int main() {
    constexpr int worker_count = 4;
    constexpr int steps_per_worker = 5;

    std::vector<std::thread> threads;
    threads.reserve(worker_count);

    for (int worker_id = 0; worker_id < worker_count; ++worker_id) {
        threads.emplace_back(worker, worker_id + 1, steps_per_worker);
    }

    for (std::thread& thread : threads) {
        thread.join();
    }

    {
        std::lock_guard<std::mutex> lock(cout_mutex);
        std::cout << "all workers done, final shared_counter=" << shared_counter
                  << ", expected=" << worker_count * steps_per_worker << '\n';
    }

    return 0;
}

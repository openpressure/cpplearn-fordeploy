#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {

std::mutex counter_mutex;
int shared_counter = 0;

std::mutex log_mutex;
std::condition_variable log_cv;
std::queue<std::string> log_queue;
bool log_finished = false;

void enqueue_log(std::string message) {
    {
        std::lock_guard<std::mutex> lock(log_mutex);
        log_queue.push(std::move(message));
    }
    log_cv.notify_one();
}

void finish_logging() {
    {
        std::lock_guard<std::mutex> lock(log_mutex);
        log_finished = true;
    }
    log_cv.notify_all();
}

void logger_thread() {
    std::unique_lock<std::mutex> lock(log_mutex);

    while (true) {
        log_cv.wait(lock, [] { return log_finished || !log_queue.empty(); });

        while (!log_queue.empty()) {
            std::string message = std::move(log_queue.front());
            log_queue.pop();

            lock.unlock();
            std::cout << message << '\n';
            lock.lock();
        }

        if (log_finished && log_queue.empty()) {
            break;
        }
    }
}

std::string make_worker_message(int worker_id, int step, int steps, int current_value) {
    std::ostringstream oss;
    oss << "worker " << worker_id << " finished step " << step << "/" << steps
        << ", shared_counter=" << current_value
        << ", thread_id=" << std::this_thread::get_id();
    return oss.str();
}

void worker(int worker_id, int steps) {
    for (int step = 1; step <= steps; ++step) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50 + worker_id * 10));

        int current_value = 0;
        {
            std::lock_guard<std::mutex> lock(counter_mutex);
            current_value = ++shared_counter;
        }

        enqueue_log(make_worker_message(worker_id, step, steps, current_value));
    }
}

}  // namespace

int main() {
    constexpr int worker_count = 4;
    constexpr int steps_per_worker = 8;

    std::thread logger(logger_thread);

    std::vector<std::thread> threads;
    threads.reserve(worker_count);

    for (int worker_id = 0; worker_id < worker_count; ++worker_id) {
        threads.emplace_back(worker, worker_id + 1, steps_per_worker);
    }

    for (std::thread& thread : threads) {
        thread.join();
    }

    enqueue_log("all workers done, final shared_counter=" + std::to_string(shared_counter) +
                ", expected=" + std::to_string(worker_count * steps_per_worker));

    finish_logging();
    logger.join();

    return 0;
}

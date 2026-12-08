#ifndef BARRIER_H
#define BARRIER_H

#include <mutex>
#include <condition_variable>
#include <vector>

class Barrier {
public:
    explicit Barrier(std::size_t total) : parked_(total, false) {}

    // рабочий поток; slot — фиксированный номер потока (0 .. total-1)
    void arrive_and_wait(std::size_t slot);
    // main: припарковать всех и дождаться
    void pause_and_wait();
    // main: отпустить всех
    void release();
    // аварийный выход (seek/stop)
    void abort();

private:
    bool allParked() const;

    std::mutex m_;
    std::condition_variable cv_;
    std::vector<bool> parked_;
    bool active_{};
    bool abort_{};
};

#endif // BARRIER_H

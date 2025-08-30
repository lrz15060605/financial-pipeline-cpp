#pragma once
#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>

template <class T>
class BlockingQueue {
public:
    void push(T item) {
        {
            std::lock_guard lk(m_);
            q_.push(std::move(item));
        }
        cv_.notify_one();
    }

    // Pop returns std::nullopt if 'closed' and empty
    std::optional<T> pop() {
        std::unique_lock lk(m_);
        cv_.wait(lk, [this]{ return closed_ || !q_.empty(); });
        if (q_.empty()) return std::nullopt;
        T item = std::move(q_.front());
        q_.pop();
        return item;
    }

    void close() {
        {
            std::lock_guard lk(m_);
            closed_ = true;
        }
        cv_.notify_all();
    }

private:
    std::queue<T> q_;
    std::mutex m_;
    std::condition_variable cv_;
    bool closed_{false};
};

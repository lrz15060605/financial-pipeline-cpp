#pragma once
#include <vector>
#include <memory>
#include <mutex>
#include <functional>

// A simple thread-safe pool for reusable buffers (e.g., std::vector<Record>).
template <class Buffer>
class BufferPool {
public:
    using Ptr = std::unique_ptr<Buffer, std::function<void(Buffer*)>>;

    explicit BufferPool(std::size_t initial = 0) {
        for (std::size_t i = 0; i < initial; ++i) {
            free_.push_back(std::make_unique<Buffer>());
        }
    }

    Ptr get() {
        std::unique_ptr<Buffer> raw;
        {
            std::lock_guard lk(m_);
            if (!free_.empty()) {
                raw = std::move(free_.back());
                free_.pop_back();
            } else {
                raw = std::make_unique<Buffer>();
                ++created_;
            }
            if (free_.size() > peak_free_) peak_free_ = free_.size();
        }
        auto deleter = [this](Buffer* buf){
            buf->clear();
            std::lock_guard lk(m_);
            free_.emplace_back(buf);
        };
        return Ptr(raw.release(), deleter);
    }

    std::size_t created() const { return created_; }
    std::size_t available() const { 
        std::lock_guard lk(m_);
        return free_.size(); 
    }

private:
    mutable std::mutex m_;
    std::vector<std::unique_ptr<Buffer>> free_;
    std::size_t created_{0};
    std::size_t peak_free_{0};
};

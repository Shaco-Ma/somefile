#ifndef BLOCKING_QUEUE_H
#define BLOCKING_QUEUE_H

#include <queue>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <utility>
#include <cstddef>

template <class T>
class BlockingQueue {
public:
    BlockingQueue() = default;
    BlockingQueue(const BlockingQueue&)            = delete;
    BlockingQueue& operator=(const BlockingQueue&) = delete;

    // 值传递：左值拷贝、右值 move
    void push(T v) {
        {
            std::lock_guard<std::mutex> lk(mtx_);
            q_.push(std::move(v));
        }                               // 先解锁
        cv_.notify_one();               // 单消费者，notify_one 足够
    }

    // 阻塞取：一直等到有数据，返回取到的值
    T pop() {
        std::unique_lock<std::mutex> lk(mtx_);
        cv_.wait(lk, [this] { return !q_.empty(); });
        T v = std::move(q_.front());
        q_.pop();
        return v;
    }

    // 超时取：超时返回 false
    bool pop_for(T& out, int timeout) {
		std::chrono::milliseconds timeout_ms(timeout);
        std::unique_lock<std::mutex> lk(mtx_);
        if (!cv_.wait_for(lk, timeout_ms, [this] { return !q_.empty(); }))
            return false;
        out = std::move(q_.front());
        q_.pop();
        return true;
    }

    // 非阻塞取
    bool try_pop(T& out) {
        std::lock_guard<std::mutex> lk(mtx_);
        if (q_.empty()) return false;
        out = std::move(q_.front());
        q_.pop();
        return true;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lk(mtx_);
        return q_.empty();
    }

    std::size_t size() const {
        std::lock_guard<std::mutex> lk(mtx_);
        return q_.size();
    }

private:
    std::queue<T>           q_;
    mutable std::mutex      mtx_;
    std::condition_variable cv_;
};

#endif


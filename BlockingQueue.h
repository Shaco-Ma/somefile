#ifndef BLOCKING_QUEUE_H
#define BLOCKING_QUEUE_H

#include <queue>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <utility>
#include <cstddef>

template <class T>
class BlockingQueue
{
	public:
		BlockingQueue() = default;
		BlockingQueue(const BlockingQueue&)            = delete;
		BlockingQueue& operator=(const BlockingQueue&) = delete;

		~BlockingQueue()
		{
			// 作为最后一道保险：唤醒所有等待者，避免析构时还有人永久阻塞。
			// 但注意：析构函数无法 join 线程；调用方必须在队列析构前
			// 停止并 join 所有使用该队列的线程，否则仍是未定义行为。
			// 这里还是不安全的,外部需要处理好相关的数据析构,避免访问非法内存
			shutdown();
		}

		void push(T v)
		{
			{
				std::lock_guard<std::mutex> lk(mtx_);
				q_.push(std::move(v));
			}
			cv_.notify_one();
		}

		// 阻塞取：有数据返回 true；队列已停止且为空返回 false。
		bool pop(T& out)
		{
			std::unique_lock<std::mutex> lk(mtx_);
			cv_.wait(lk, WaitPred(*this));
			if (q_.empty()) return false;   // 已停止且空
			out = std::move(q_.front());
			q_.pop();
			return true;
		}

		// 超时取：取到返回 true；超时或已停止且空返回 false。
		bool pop_for(T& out, int timeout_ms)
		{
			std::chrono::milliseconds timeout(timeout_ms);
			std::unique_lock<std::mutex> lk(mtx_);
			if (!cv_.wait_for(lk, timeout, WaitPred(*this)))
				return false;
			if (q_.empty()) return false;
			out = std::move(q_.front());
			q_.pop();
			return true;
		}

		// 非阻塞取
		bool try_pop(T& out)
		{
			std::lock_guard<std::mutex> lk(mtx_);
			if (q_.empty()) return false;
			out = std::move(q_.front());
			q_.pop();
			return true;
		}

		// 停止队列：唤醒所有等待者，之后 pop 在数据耗尽后返回 false。
		void shutdown()
		{
			{
				std::lock_guard<std::mutex> lk(mtx_);
				stopped_ = true;
			}
			cv_.notify_all();
		}

		bool is_stopped() const
		{
			std::lock_guard<std::mutex> lk(mtx_);
			return stopped_;
		}

		bool empty() const
		{
			std::lock_guard<std::mutex> lk(mtx_);
			return q_.empty();
		}

		std::size_t size() const
		{
			std::lock_guard<std::mutex> lk(mtx_);
			return q_.size();
		}

	private:
		// 谓词：队列非空 或 已停止。等价于 [this]{ return stopped_ || !q_.empty(); }
		struct WaitPred
		{
			const BlockingQueue& self;
			explicit WaitPred(const BlockingQueue& s) : self(s) {}
			bool operator()() const
			{
				return self.stopped_ || !self.q_.empty();
			}
		};

		std::queue<T>           q_;
		mutable std::mutex      mtx_;
		std::condition_variable cv_;
		bool                    stopped_ = false;
};

#endif

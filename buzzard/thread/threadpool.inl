#ifndef BUZZARD_THREADPOOL_INL
#define BUZZARD_THREADPOOL_INL

#ifndef BUZZARD_THREADPOOL_HPP_INCLUDED
#include "threadpool.hpp"
#endif

namespace buzz::thread {

inline ThreadPool::ThreadPool(std::size_t thread_count, unsigned int max_queue_size)
    : running_(true)
    , max_queue_size_((max_queue_size < 2) ? 2 : max_queue_size_)
{
    for (auto index = 0; index < thread_count; ++index) {
        workerpool_.emplace_back([this]{ this->registerThread();});
    }
}

inline ThreadPool::~ThreadPool() {
    running_.store(false);
    task_condition_var_.notify_all();
    qspace_condition_var_.notify_all();
    for (std::thread &worker : workerpool_) { if (worker.joinable()) { worker.join(); }}
}

template<typename F, typename... Args>
inline auto ThreadPool::submit(F&& fnc, Args&&... args) -> std::future<decltype(fnc(args...))> {
    using ReturnT = decltype(fnc(args...));
    std::shared_ptr<std::packaged_task<ReturnT()>> task_ptr = std::make_shared<std::packaged_task<ReturnT()>>(std::bind(std::forward<F>(fnc), std::forward<Args>(args)));
    std::future<ReturnT> fresult = task_ptr->get_future();
    {
        std::lock_guard<std::mutex> lock(queue_mtx_);
        qspace_condition_var_.wait(lock, [this] { return !running_.load() || this->taskqueue_.size() < this->max_queue_size_;});
        // return future::broken_promise if the threadpool is not running.
        if (!running_.load()) return fresult; 
        taskqueue_.emplace([task_ptr](){ (*task_ptr)(); });
    }
    task_condition_var_.notify_one();
    return fresult;
}

template<typename F>
inline auto ThreadPool::submit(F&& fnc) -> void {
    {
        std::lock_guard<std::mutex> lock(queue_mtx_);
        qspace_condition_var_.wait(lock, [this] { return !running_.load() || this->taskqueue_.size() < this->max_queue_size_;});
        if (!running_.load()) return;
        taskqueue_.emplace(std::forward<F>(fnc));
    }
    task_condition_var_.notify_one();
}

inline void ThreadPool::registerThread() {
    for (;;) {
        Task task;
        {
            std::unique_lock<std::mutex> lock(this->queue_mtx_);
            this->task_condition_var_.wait(lock, [this] { return !this->taskqueue_.empty() || !this->running_;});
            if (!this->running_ && this->taskqueue_.empty()) return;
            task = std::move(this->taskqueue_.front());
            this->taskqueue_.pop();
        }
        qspace_condition_var_.notify_one();
        if (task != nullptr) task();
    }
}

}

#endif
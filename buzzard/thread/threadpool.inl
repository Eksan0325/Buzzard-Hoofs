#ifndef BUZZARD_THREADPOOL_INL
#define BUZZARD_THREADPOOL_INL

#ifndef BUZZARD_THREADPOOL_HPP_INCLUDED
#include "threadpool.hpp"
#endif

namespace buzz::thread {

inline ThreadPool::ThreadPool(std::size_t thread_count)
    : running_(true) 
{
    for (auto index = 0; index < thread_count; ++index) {
        workerpool_.emplace_back([this]{ this->registerThread();});
    }
}

inline ThreadPool::~ThreadPool() {
    running_.store(false);
    condition_var_.notify_all();
    for (std::thread &worker : workerpool_) { if (worker.joinable()) { worker.join(); }}
}

template<typename F, typename... Args>
inline auto ThreadPool::submit(F&& fnc, Args&&... args) -> std::future<decltype(fnc(args...))> {
    using ReturnT = decltype(fnc(args...));
    std::shared_ptr<std::packaged_task<ReturnT()>> task_ptr = std::make_shared<std::packaged_task<ReturnT()>>(std::bind(std::forward<F>(fnc), std::forward<Args>(args)));
    std::future<ReturnT> fresult = task_ptr->get_future();
    {
        std::lock_guard<std::mutex> lock(queue_mtx_);
        taskqueue_.emplace([task_ptr](){ (*task_ptr)(); });
    }
    condition_var_.notify_one();
    return fresult;
}

inline void ThreadPool::registerThread() {
    for (;;) {
        Task task;
        {
            std::unique_lock<std::mutex> lock(this->queue_mtx_);
            this->condition_var_.wait(lock, [this] { return !this->taskqueue_.empty() || !this->running_;});
            if (!this->running_ && this->taskqueue_.empty()) return;
            task = std::move(this->taskqueue_.front());
            this->taskqueue_.pop();
        }
        if (task != nullptr) task();
    }
}

}

#endif
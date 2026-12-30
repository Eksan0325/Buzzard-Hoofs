/**
 * @brief  Buzzard-Hoofs ThreadPool class header file.
 * @author Eksan Ablikim
 */

#ifndef BUZZARD_THREADPOOL_HPP
#define BUZZARD_THREADPOOL_HPP
#define BUZZARD_THREADPOOL_HPP_INCLUDED

#include <queue>
#include <vector>
#include <memory>
#include <thread>
#include <functional>
#include <future>
#include <atomic>
#include <condition_variable>
#include <cstddef>

namespace buzz::thread {

static constexpr std::size_t DEFAULT_THREAD_COUNT = 4;
static constexpr std::size_t MAX_THREAD_COUNT = 16;

class ThreadPool {
    typedef std::function<void()> Task;
public:
    explicit ThreadPool(std::size_t thread_count = DEFAULT_THREAD_COUNT, unsigned int max_que_size = 1024);
    ~ThreadPool();

    /**
     * @brief Submit a task to the thread pool.
     * @result The std::future result of the task.
     * @note This function use the decltype to deduce return type. because the std::result_of is deprecated since C++17, and std::invoke_result is not available before C++17 version.
     * also use decltype to deduce, you need watchout about member function to use std::bind to bind the member function and the object pointer.
     */
    template<typename F, typename... Args>
    auto submit(F&& fnc, Args&&... args) -> std::future<decltype(fnc(args...))>;
    /**
     * @brief Submit a task to the thread pool without return value and args.
     * @result void
     */
    template<typename F>
    auto submit(F&& fnc) -> void;

private:
    void registerThread();

private:
    std::vector<std::thread> workerpool_;
    std::queue<Task> taskqueue_;
    std::mutex queue_mtx_;
    std::condition_variable task_condition_var_;
    std::condition_variable qspace_condition_var_;
    std::atomic_bool running_;
    unsigned int max_queue_size_;
};
}

#include "threadpool.inl"

#endif
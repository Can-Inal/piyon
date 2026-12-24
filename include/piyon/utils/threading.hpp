#pragma once

#include <condition_variable>
#include <cstddef>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace piyon
{
    class thread_pool
    {
    public:
        explicit thread_pool(std::size_t threads);
        ~thread_pool();

        thread_pool(const thread_pool&) = delete;
        thread_pool& operator=(const thread_pool&) = delete;

        // Submits a callable to the thread pool and returns a future
        // through which its result can be retrieved.
        template <typename F>
        [[nodiscard]] auto submit(F&& fn)
        {
            // Determine the return type of the stored callable.
            using result_type = std::invoke_result_t<std::decay_t<F>&>;

            // Wrap the callable into a packaged task.
            // Perfect forwarding preserves whether fn should be copied or moved.
            std::packaged_task<result_type()> packaged(std::forward<F>(fn));

            // Retrieve the future before transferring ownership of the task.
            // The future provides access to the result once the task is executed.
            auto future = packaged.get_future();

            {
                // Protect the shared task queue and shutdown flag.
                std::lock_guard lock(m_mutex);

                // Reject new tasks if the thread pool is shutting down.
                if (m_stopping)
                    throw std::runtime_error("Cannot submit task to a stopping thread pool");

                // Transfer ownership of the packaged task into the queue.
                m_tasks.emplace(std::move(packaged));
            }

            // Wake one worker after releasing the mutex.
            m_cv.notify_one();

            // Return the future without waiting for the task to finish.
            return future;
        }

    private:
        void worker_loop();
        void shutdown();

    private:
        using task = std::move_only_function<void()>;

        std::queue<task> m_tasks;
        std::mutex m_mutex;
        std::condition_variable m_cv;

        bool m_stopping{false};

        std::vector<std::jthread> m_workers;
    };

} // namespace piyon

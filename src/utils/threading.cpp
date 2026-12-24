#include "piyon/utils/threading.hpp"

#include <utility>

namespace piyon
{
    thread_pool::thread_pool(std::size_t threads)
    {
        // ensure that at least one worker is available
        threads = threads == 0 ? 1 : threads;
        m_workers.reserve(threads);

        // ensure that all threads are created succesfully.
        // otherwise shutdown and destroy everything.
        try
        {
            for (std::size_t i = 0; i < threads; ++i)
            {
                m_workers.emplace_back([this]()
                {
                    worker_loop();
                });
            }
        }
        catch (...)
        {
            shutdown();
            throw;
        }
    }

    thread_pool::~thread_pool()
    {
        shutdown();
    }

    void thread_pool::worker_loop()
    {
        // repeate forever
        while (true)
        {
            // acquire mutex
            std::unique_lock lock(m_mutex);

            // put the worker to sleep until work becomes available
            // wait() automatically:
            // - Releases the mutex while sleeping.
            // - Reacquires it when waking up.
            // - Rechecks the predicate.
            // - Returns only when the predicate is true.
            m_cv.wait(lock, [this]()
            {
                return m_stopping || !m_tasks.empty();
            });

            // check whether the worker should terminate
            if (m_stopping && m_tasks.empty())
                break;

            // otherwise there is a task waiting to be executed.

            // move the task into the thread so it can execute.
            auto task = std::move(m_tasks.front());

            // remove it from the queue.
            m_tasks.pop();

            // release the mutex before executing the task so that other tasks can be picked by other threads
            // if we do not release the mutex now then other threads will wait until we are done with our task
            // this is not quite parallel processing :)
            lock.unlock();

            // now we execute the task
            task();
        }
    }

    void thread_pool::shutdown()
    {
        {
            std::unique_lock lock(m_mutex);
            m_stopping = true;
        }

        m_cv.notify_all();

        for (auto& worker : m_workers)
        {
            if (worker.joinable())
                worker.join();
        }
    }
} // namespace piyon

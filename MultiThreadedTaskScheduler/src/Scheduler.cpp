#include "../include/Scheduler.h"

Scheduler::Scheduler(size_t numThreads) : stop(false)
{
    for (size_t i = 0; i < numThreads; i++)
    {
        workers.emplace_back(&Scheduler::workerLoop, this);
    }
    timerThread = std::thread(&Scheduler::timerLoop, this);
}

void Scheduler::submit(std::function<void()> task, int priority)
{
    if (stop.load())
        return;
    {
        std::lock_guard<std::mutex> lock(queueMutex);
        taskQueue.push({Task{priority, task}});
    }
    cv.notify_one();
}
void Scheduler::schedule_after(std::chrono::milliseconds delay,
                               std::function<void()> task,
                               int priority)
{
    if (stop.load())
        return;

    auto executeTime =
        std::chrono::steady_clock::now() + delay;

    {
        std::lock_guard<std::mutex> lock(timerMutex);
        delayedTasks.push(
            TimedTask{
                executeTime,
                Task{priority, std::move(task)}});
    }

    timerCv.notify_one();
}
void Scheduler::workerLoop()
{
    while (true)
    {
        std::function<void()> task;

        {
            std::unique_lock<std::mutex> lock(queueMutex);

            cv.wait(lock, [this]
                    { return stop || !taskQueue.empty(); });

            if (stop.load() && taskQueue.empty())
                return;

            task = std::move(taskQueue.top().work);
            taskQueue.pop();
        }

        task();
    }
}
void Scheduler::timerLoop()
{
    while (!stop.load())
    {
        std::unique_lock<std::mutex> lock(timerMutex);

        if (delayedTasks.empty())
        {
            timerCv.wait(lock, [this]
                         { return stop.load() || !delayedTasks.empty(); });

            if (stop.load())
                return;
        }
        else
        {
            auto now = std::chrono::steady_clock::now();
            auto nextTime = delayedTasks.top().executeAt;

            if (now >= nextTime)
            {
                auto timedTask = delayedTasks.top();
                delayedTasks.pop();
                lock.unlock();

                // Move ready task to main queue
                {
                    std::lock_guard<std::mutex> qlock(queueMutex);
                    taskQueue.push(std::move(timedTask.task));
                }

                cv.notify_one();
            }
            else
            {
                timerCv.wait_until(lock, nextTime);
            }
        }
    }
}
Scheduler::~Scheduler()
{
    stop.store(true);

    // Wake up all threads
    cv.notify_all();
    timerCv.notify_all();

    if (timerThread.joinable())
        timerThread.join();

    for (auto &t : workers)
        if (t.joinable())
            t.join();
}

#pragma once
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>
struct Task
{
    int priority;
    std::function<void()> work;
};
struct TaskCompare
{
    bool operator()(const Task &a, const Task &b)
    {
        return a.priority < b.priority;
    }
};
struct TimedTask
{
    std::chrono::steady_clock::time_point executeAt;
    Task task;
};

// Min-heap (earliest time first)
struct TimedTaskCompare
{
    bool operator()(const TimedTask &a,
                    const TimedTask &b) const
    {
        return a.executeAt > b.executeAt;
    }
};
class Scheduler
{
public:
    Scheduler(size_t numThreads);
    ~Scheduler();

    void submit(std::function<void()> task, int priority = 0);
    void schedule_after(std::chrono::milliseconds delay,
                        std::function<void()> task,
                        int priority = 0);

private:
    void workerLoop();
    void timerLoop();
    std::vector<std::thread> workers;
    std::priority_queue<Task, std::vector<Task>, TaskCompare> taskQueue;
    std::priority_queue<
        TimedTask,
        std::vector<TimedTask>,
        TimedTaskCompare>
        delayedTasks;
    std::mutex queueMutex;
    std::condition_variable cv;
    std::mutex timerMutex;
    std::condition_variable timerCv;
    std::thread timerThread;
    std::atomic<bool> stop;
};

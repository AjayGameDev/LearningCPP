#pragma once
#include <functional>
#include <mutex>
#include <queue>
#include <vector>
#include <thread>


class Threadpool
{
    std::atomic<bool> Exiting {false};
    std::vector<std::jthread> threads;

    std::queue<std::move_only_function<void()>> taskQueue; //  std::function<ReturnType(parameters)> variableName;     Example:  std::function<void(int,float)> cullingFunctions;
    std::mutex queueMutex;
    std::atomic<uint32_t> taskCount{0};
    std::atomic<uint32_t> unfinishedTasks{0};


    void WaitOrWork()
    {
        while (true)
        {
            if (Exiting)
                return;

            taskCount.wait(0); // this is kindof while loop putting thread to sleep until task count is not zero

            if (Exiting)
                return;     // after wake up execution will start from taskCount.wait so check if this is for exiting

            RunTask();

        }
    }

public:

    explicit Threadpool(const uint32_t threadCount)
    {
        threads.reserve(threadCount);
        for (int i = 0; i < threadCount; ++i)
        {
            threads.emplace_back([this](){WaitOrWork();});
        }
    }

    bool IsWorking()
    {
        if (unfinishedTasks.load() > 0)
            return true;
        else
            return false;
    }

    void Enqueue(std::move_only_function<void()> function)
    {
        {
            std::scoped_lock lock(queueMutex);        // lock the queue
            taskQueue.emplace(std::move(function));
            unfinishedTasks.fetch_add(1);
            taskCount.fetch_add(1);
        }                                           // queue will be unlocked here automatically after it goes out of scope

        taskCount.notify_one(); // notify after releasing the lock
    }

    void Wait()
    {
        while (IsWorking())
        {
            //std::this_thread::yield(); // main thread is just waiting, sitting idle until work finishes
            if (!RunTask())
                std::this_thread::yield(); // now main thread is participating too [it will grab tasks but wait if it's done,queue is empty but other threads are still finishing their tasks]
        }

    }

    bool RunTask()
    {
        if (taskCount.load(std::memory_order_relaxed) == 0)
            return false;

        std::move_only_function<void()> task;

        {
            std::scoped_lock lock(queueMutex);    // it will be unlocked after getting out of scope
            if (!taskQueue.empty())
            {
                task = std::move(taskQueue.front());
                taskQueue.pop();

                taskCount.fetch_sub(1);
            }

        }

        if (task)
        {
            task();
            unfinishedTasks.fetch_sub(1);
            return true;
        }

        return false;
    }

    ~Threadpool()
    {
        Exiting = true;
        taskCount.fetch_add(1); // threads are waiting on the taskCount so set it 1 to wake them up so they can exit
        taskCount.notify_all(); // tell OS to wakeup all threads sleeping on this variable
    }

};
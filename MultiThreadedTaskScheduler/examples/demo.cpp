#include "Scheduler.h"
#include <iostream>
#include <chrono>

std::mutex coutMutex;

void exampleTask(int id, int pr)
{
    {
        std::lock_guard<std::mutex> lock(coutMutex);
        std::cout << "Task " << id
                  << " with priority " << pr
                  << " executed by thread "
                  << std::this_thread::get_id()
                  << std::endl;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
}

int main()
{
    Scheduler scheduler(3);

    scheduler.submit([]
                     { exampleTask(1, 1); }, 1);
    scheduler.submit([]
                     { exampleTask(2, 5); }, 5);
    scheduler.submit([]
                     { exampleTask(3, 2); }, 2);
    scheduler.submit([]
                     { exampleTask(4, 10); }, 10);
    scheduler.submit([]
                     { exampleTask(5, 3); }, 3);

    return 0;
}

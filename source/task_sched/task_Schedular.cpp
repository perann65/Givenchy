#include <vector>
#include "../mem_module/memory.hpp"
#include "../Engine/CheatEntry.hpp"
#include "../Players/offsets.hpp"

uintptr_t Engine::TaskScheduler::GetScheduler() {
    mem::base = mem::GetProcessBase();
    uintptr_t scheduler = mem::base ? mem::read<uintptr_t>(mem::base + Offsets::TaskScheduler::Pointer) : 0;
    return scheduler;
}

std::vector<Engine::Instance> Engine::TaskScheduler::GetJobs() {
    std::vector<Engine::Instance> Jobs;
    uintptr_t Scheduler = Engine::TaskScheduler{}.GetScheduler();
    if (!Scheduler) {
        std::cout << "[-] No scheduler found!" << std::endl;
        return Jobs;
    }

    uintptr_t JobStart = mem::read<uintptr_t>(Scheduler + Offsets::TaskScheduler::JobStart);
    uintptr_t JobEnd = mem::read<uintptr_t>(Scheduler + Offsets::TaskScheduler::JobEnd);

    if (JobStart && JobEnd && JobStart < JobEnd) {
        for (uintptr_t Job = JobStart; Job < JobEnd; Job += 0x10) {
            uintptr_t JobAddy = mem::read<uintptr_t>(Job);
            if (JobAddy) {
                Jobs.emplace_back(JobAddy);
            }
        }
    }
    return Jobs;
}

std::string Engine::TaskScheduler::GetJobName(Engine::Instance instance) {
    std::string JobName = Engine::Instance::ReadString(instance.address + Offsets::TaskScheduler::JobName);
    return JobName;
}

uintptr_t Engine::TaskScheduler::GetJobByName(const std::string& Name) {
    uintptr_t Scheduler = Engine::TaskScheduler{}.GetScheduler();
    if (!Scheduler) {
        return 0;
    }

    uintptr_t JobStart = mem::read<uintptr_t>(Scheduler + Offsets::TaskScheduler::JobStart);
    if (!JobStart) {
        return 0;
    }

    uintptr_t JobEnd = mem::read<uintptr_t>(Scheduler + Offsets::TaskScheduler::JobEnd);
    if (!JobEnd) {
        return 0;
    }

    if (JobStart >= JobEnd) {
        return 0;
    }

    for (uintptr_t i = JobStart; i < JobEnd; i += 0x10) {
        uintptr_t JobAddy = mem::read<uintptr_t>(i);
        if (!JobAddy) continue;

        std::string JobName = Engine::Instance::ReadString(JobAddy + Offsets::TaskScheduler::JobName);
        if (JobName.contains(Name)) {
            return JobAddy;
        }
    }

    return 0; // where was i
}
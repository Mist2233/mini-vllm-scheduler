#include <algorithm>
#include <format>
#include <iostream>
#include <vector>

#include "request.h"
#include "scheduler.h"

// 生成 20 个同时到达的请求（arrival_time 全为 0）。
// prompt 长度故意打乱顺序（长请求在前、短请求在后），
// 这样 FCFS 和 SJF 才有"选择分歧"——否则策略没得选，结果会一样。
std::vector<Request> gen_requests() {
    std::vector<Request> reqs;
    int prompts[] = {100, 95, 90, 85, 80, 70, 60, 50, 45, 40,
                     35,  30, 25, 20, 18, 15, 12, 10, 8,  5};
    for (int i = 0; i < 20; i++) {
        reqs.emplace_back(i + 1, 0, prompts[i], prompts[i] * 3);
    }
    return reqs;
}

void run_once(Policy policy, int bm_size, const std::vector<Request>& reqs) {
    std::cout << std::format("\n========== Running with policy {} ==========\n",
                             (policy == Policy::FCFS ? "FCFS" : "SJF"))
              << std::endl;

    Scheduler sched(100, bm_size, policy);

    int max_arrival = 0;
    for (const auto& r : reqs) {
        max_arrival = std::max(max_arrival, r.arrival_time_);
    }

    for (int t = 0; t < 2000; t++) {
        for (const auto& req : reqs) {
            if (req.arrival_time_ == t) {
                sched.add_request(req);
            }
        }
        sched.schedule(t);
        if (sched.all_requests_completed() && t >= max_arrival) {
            break;
        }
    }

    sched.print_summary();
}

int main() {
    auto reqs = gen_requests();
    constexpr int BM_SIZE = 30;  // 30 个 block：让显存紧张但又不至于饿死

    run_once(Policy::FCFS, BM_SIZE, reqs);
    run_once(Policy::SJF, BM_SIZE, reqs);
}

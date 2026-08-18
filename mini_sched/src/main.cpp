#include <format>
#include <iostream>

#include "request.h"
#include "scheduler.h"

int main() {
    Request req1(1, 0, 10, 15);
    Request req2(2, 2, 21, 50);
    Request req3(3, 3, 10, 30);
    Request req4(4, 5, 21, 50);
    Request req5(5, 8, 10, 30);

    std::vector<Request> reqs = {req1, req2, req3, req4, req5};

    int max_arrival = 0;
    for (const auto& r: reqs) max_arrival = std::max(max_arrival, r.arrival_time_);

    Scheduler sched(100, 6);

    for (int t = 0; t < 60; t++) {
        bool is_arrived = false;
        for (const auto& req : reqs) {
            if (req.arrival_time_ == t) {
                std::cout << std::format("[t={}] Req#{} arrived, ", t, req.id_) << std::endl;
                sched.add_request(req);
                is_arrived = true;
            }
        }

        if (!is_arrived) {
            std::cout << std::format("[t={}] no arrival, ", t) << std::endl;
        }

        sched.schedule(t);
        sched.print_all_requests();
        std::cout << "================================" << std::endl;

        if (sched.all_requests_completed() && t >= max_arrival) {
            break;
        }
    }

    sched.print_summary();
}
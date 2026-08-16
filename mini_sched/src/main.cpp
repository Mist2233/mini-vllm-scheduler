#include "request.h"
#include <iostream>
#include "scheduler.h"
#include <format>

int main() {
    Request req1(1, 0, 10, 15);
    Request req2(2, 2, 21, 50);
    Request req3(3, 3, 10, 30);
    Request req4(4, 5, 21, 50);
    Request req5(5, 8, 10, 30);

    std::vector<Request> reqs = {req1, req2, req3, req4, req5};


    Scheduler sched(100, 64);

    for (int t = 0; t < 20; t++) {
        bool is_arrived = false;
        for (const auto& req: reqs) {
            if (req.arrival_time_ == t) {
                std::cout << std::format("[t={}] Req#{} arrived, ", t, req.id_);
                sched.add_request(req);
                is_arrived = true;
            }
        }

        if (!is_arrived) {
            std::cout << std::format("[t={}] no arrival, ", t);
        }

        sched.schedule();
        sched.print_waiting_and_running();
    
    }
}
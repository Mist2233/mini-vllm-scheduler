#include "scheduler.h"
#include <iostream>
#include "request.h"
#include <format>

bool Scheduler::add_request(const Request& req) {
    if (waiting_reqs_.size() >= capacity_) {
        return false;
    }
    
    waiting_reqs_.push_back(req);
    return true;
}

int Scheduler::waiting_size() const {
    return waiting_reqs_.size();
}

void Scheduler::print_waiting_and_running() const {
    std::cout << "waiting list is: [";
    
    for (const auto& req: waiting_reqs_) {
        std::cout << req << ", ";
    }
    std::cout << "]" << std::endl;

    std::cout << "running list is: [";

    for (const auto& req : running_reqs_) {
        std::cout << req << ", ";
    }
    std::cout << "]" << std::endl;
}


void Scheduler::schedule() {
    // step 3: do the decode for every requests in the running list.
    for (auto& req : running_reqs_) {
        req.num_generated_++;
        if (req.missing_block_num() > 0) {
            if (bm_.allocate_request_block(req)) {
                // case 1: allocation succeeded.
            } else {
                // case 2: allocation failed. TODO: do the preemption.
                std::cout << std::format("Allocation Fails for req#{}", req.id_) << std::endl;
            }
        }
    }

    // step1: scan the running list to remove the already complete requests and free the corresponding blocks.
    for (auto it = running_reqs_.begin(); it != running_reqs_.end(); ) {
        if (it->is_completed()) {
            bm_.free_request_block(*it);
            it = running_reqs_.erase(it);
        } else {
            it++;
        }
    }

    // step 2: scan the waiting list to move dealable requests into running list.
    for (auto it = waiting_reqs_.begin(); it != waiting_reqs_.end(); ) {
        if (bm_.allocate_request_block(*it)) {
            it->state_ = RequestState::RUNNING;
            running_reqs_.push_back(*it);
            it = waiting_reqs_.erase(it);
        } else {
            it++;
        }
    }

}
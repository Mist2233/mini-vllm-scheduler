#include "scheduler.h"
#include <format>
#include <iostream>
#include "request.h"

bool Scheduler::add_request(const Request& req) {
    if (waiting_reqs_.size() >= capacity_) {
        return false;
    }

    waiting_reqs_.push_back(req);
    return true;
}

auto Scheduler::pick_evict() const { return running_reqs_.begin(); }

int Scheduler::total_request_num() const {
    return waiting_reqs_.size() + running_reqs_.size() + swapped_reqs_.size();
}

int Scheduler::waiting_size() const { return waiting_reqs_.size(); }

void Scheduler::print_all_requests() const {
    std::cout << "waiting list is: [";

    for (const auto& req : waiting_reqs_) {
        std::cout << req << ", ";
    }
    std::cout << "]" << std::endl;

    std::cout << "running list is: [";

    for (const auto& req : running_reqs_) {
        std::cout << req << ", ";
    }
    std::cout << "]" << std::endl;

    std::cout <<"swapped list is: [";

    for (const auto& req: swapped_reqs_) {
        std::cout << req << ", ";
    }
    std::cout << "]" << std::endl;
}

void Scheduler::schedule() {
    // step 1: do the decode for every requests in the running list.
    for (auto it = running_reqs_.begin(); it != running_reqs_.end();) {
        it->num_generated_++;
        if (it->missing_block_num() > 0) {
            if (bm_.allocate_request_block(*it)) {
                // case 1: allocation succeeded. do nothing.
                it++;
            } else {
                bm_.free_request_block(*it);
                it->state_ = RequestState::PENDING;
                swapped_reqs_.push_back(*it);
                it = running_reqs_.erase(it);
            }
        } else {
            it++;
        }
    }

    // step 2: scan the running list to remove the already complete requests and
    // free the corresponding blocks.
    for (auto it = running_reqs_.begin(); it != running_reqs_.end();) {
        if (it->is_completed()) {
            bm_.free_request_block(*it);
            it = running_reqs_.erase(it);
        } else {
            it++;
        }
    }

    // step 3: scan the waiting list to move dealable requests into running
    // list.
    for (auto it = waiting_reqs_.begin(); it != waiting_reqs_.end();) {
        if (bm_.allocate_request_block(*it)) {
            it->state_ = RequestState::RUNNING;
            running_reqs_.push_back(*it);
            it = waiting_reqs_.erase(it);
        } else {
            // do preemption for the newly-arrived request.
            bool can_allocated = true;
            while (!bm_.allocate_request_block(*it)) {
                if (running_reqs_.empty()) {
                    can_allocated = false;
                    break;
                }

                const auto& to_be_evicted = pick_evict();
                Request target_request = *to_be_evicted;
                bm_.free_request_block(target_request);
                target_request.state_ = RequestState::PENDING;
                swapped_reqs_.push_back(target_request);
                running_reqs_.erase(to_be_evicted);
            }
            
            if (can_allocated) {
                it->state_ = RequestState::RUNNING;
                running_reqs_.push_back(*it);
                it = waiting_reqs_.erase(it);
            } else {
                it++;
            }
        }
    }

    // step 4: scan the swapped list to find the dealable request.
    for (auto it = swapped_reqs_.begin(); it != swapped_reqs_.end();) {
        if (bm_.allocate_request_block(*it)) {
            it->state_ = RequestState::RUNNING;
            running_reqs_.push_back(*it);
            it = swapped_reqs_.erase(it);
        } else {
            it++;
        }
    }
}
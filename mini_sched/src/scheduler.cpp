#include "scheduler.h"
#include <format>
#include <iostream>
#include "request.h"

bool Scheduler::add_request(const Request& req) {
    if (waiting_reqs_.size() >= capacity_) {
        return false;
    }

    waiting_reqs_.push_back(req);
    request_cnt_++;
    return true;
}

auto Scheduler::pick_evict() const { return running_reqs_.begin(); }

Scheduler::ReqIter Scheduler::pick_next() {
    switch (policy_)
    {
    case Policy::SJF:
        return pick_next_sjf();
    case Policy::FCFS:
        return pick_next_fcfs();
    }

    return pick_next_fcfs();
}

Scheduler::ReqIter Scheduler::pick_next_fcfs() {
    return waiting_reqs_.begin();
}

Scheduler::ReqIter Scheduler::pick_next_sjf() {
    auto best = waiting_reqs_.begin();

    for (auto it = waiting_reqs_.begin(); it != waiting_reqs_.end(); it++) {
        if (it->prompt_tokens_ < best->prompt_tokens_) {
            best = it;
        }
    }

    return best;
}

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

bool Scheduler::all_requests_completed() const {
    return (waiting_reqs_.empty() && running_reqs_.empty() && swapped_reqs_.empty());
}

void Scheduler::print_summary() const {
    std::cout << std::format(
        "======== Summary =======\nTotal requests: {}\nAvg latency: {}\nMax batch size: {}\nPreemptions: {}\nAll requests compelted: {}\n", 
        request_cnt_,
        (double)total_latency_/finished_req_cnt_,
        max_running_size_,
        preemption_cnt_,
        all_requests_completed()
    ) << std::endl;
}

void Scheduler::schedule(int time) {
    if (all_requests_completed()) {
        finished_time_ = time;
        return;
    }

    // step 1: do the decode for every requests in the running list.
    for (auto it = running_reqs_.begin(); it != running_reqs_.end();) {
        it->num_generated_++;
        if (it->missing_block_num() > 0) {
            if (bm_.allocate_request_block(*it)) {
                // case 1: allocation succeeded. do nothing.
                it++;
            } else {
                std::cout << std::format("Log: Req#{} swapped out for self-increment.", it->id_) << std::endl;
                preemption_cnt_++;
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
            it->completion_time_ = time;
            finished_req_cnt_++;
            total_latency_ += (it->completion_time_ - it->arrival_time_);
            bm_.free_request_block(*it);
            it = running_reqs_.erase(it);
        } else {
            it++;
        }
    }

    // step 3: scan the waiting list to move dealable requests into running
    // list.
    while (true) {
        auto it = pick_next();
        if (it == waiting_reqs_.end()) break;

        if (bm_.allocate_request_block(*it)) {
            std::cout << std::format("Log: Req#{} get into the running list from the waiting list without preemption.", it->id_) << std::endl;
            it->state_ = RequestState::RUNNING;
            running_reqs_.push_back(*it);
            waiting_reqs_.erase(it);
        } else {
            // do preemption for the newly-arrived request.
            bool can_allocated = true;
            while (!bm_.allocate_request_block(*it)) {
                if (running_reqs_.empty()) {
                    std::cout << "Failure: no more block for this preemption."
                              << std::endl;
                    can_allocated = false;
                    break;
                }

                const auto& to_be_evicted = pick_evict();
                std::cout << std::format(
                                 "Log: Req#{} swapped out for other requests.",
                                 to_be_evicted->id_)
                          << std::endl;
                preemption_cnt_++;
                Request target_request = *to_be_evicted;
                bm_.free_request_block(target_request);
                target_request.state_ = RequestState::PENDING;
                swapped_reqs_.push_back(target_request);
                running_reqs_.erase(to_be_evicted);
            }

            if (can_allocated) {
                std::cout << std::format(
                                 "Log: Req#{} get into the running list from "
                                 "the waiting list",
                                 it->id_)
                          << std::endl;
                it->state_ = RequestState::RUNNING;
                running_reqs_.push_back(*it);
                waiting_reqs_.erase(it);
            } else {
                break;
            }
        }
    }

    // step 4: scan the swapped list to find the dealable request.
    for (auto it = swapped_reqs_.begin(); it != swapped_reqs_.end();) {
        if (bm_.allocate_request_block(*it)) {
            std::cout << std::format("Log: Req#{} get back to running list from the swapped list.", it->id_) << std::endl;
            it->state_ = RequestState::RUNNING;
            running_reqs_.push_back(*it);
            it = swapped_reqs_.erase(it);
        } else {
            it++;
        }
    }

    // step 5: update the max_running_size_.
    max_running_size_ = std::max(max_running_size_, (int)running_reqs_.size());
}
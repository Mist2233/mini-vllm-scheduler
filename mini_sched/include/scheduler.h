#pragma once

#include <deque>

#include "block_manager.h"
#include "request.h"

class Scheduler {
    std::deque<Request>
        waiting_reqs_;  // requests that are waiting to be scheduled to run.
    std::deque<Request> running_reqs_;  // requests that are running.
    std::deque<Request>
        swapped_reqs_;  // requests that be preempted from the running list.
    BlockManager bm_;   // block manager.
    int capacity_;      // max number of all the requests.
   public:
    // constructor.
    Scheduler(int capacity, int bm_size) : bm_(bm_size), capacity_(capacity) {}

    // return the total requests number in the scheduler.
    int total_request_num() const;

    // add a request into the waiting list. return true if the addition
    // scucceeded.
    bool add_request(const Request& req);

    // pick the earliest request in the running list(i.e., the front of running
    // list) for eviction.
    auto pick_evict() const;

    // return the size of waiting list.
    int waiting_size() const;

    // print the waiting list and the running list.
    void print_all_requests() const;

    // do the main process of the schedule.
    void schedule();
};
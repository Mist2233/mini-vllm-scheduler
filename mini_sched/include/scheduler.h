#pragma once

#include <deque>

#include "block_manager.h"
#include "request.h"

enum class Policy {FCFS, SJF};

class Scheduler {
    using ReqIter = std::deque<Request>::iterator;

    std::deque<Request> waiting_reqs_;  // requests that are waiting to be scheduled to run.
    std::deque<Request> running_reqs_;  // requests that are running.
    std::deque<Request> swapped_reqs_;  // requests that be preempted from the running list.
    BlockManager bm_;   // block manager.
    int capacity_;      // max number of all the requests.
    int max_running_size_;
    int preemption_cnt_;
    int total_latency_;
    int request_cnt_;
    int finished_time_;
    int finished_req_cnt_;
    Policy policy_;
public:
    // constructor.
    Scheduler(int capacity, int bm_size, Policy policy) : bm_(bm_size), capacity_(capacity), max_running_size_(0), preemption_cnt_(0), total_latency_(0), request_cnt_(0), finished_req_cnt_(0), policy_(policy) {}

    // return the total requests number in the scheduler.
    int total_request_num() const;

    // add a request into the waiting list. return true if the addition
    // scucceeded.
    bool add_request(const Request& req);

    // pick the earliest request in the running list(i.e., the front of running
    // list) for eviction.
    auto pick_evict() const;

    // pick the next request in waiting list to move into the running list.
    // there are two policies to choose.
    ReqIter pick_next();
    ReqIter pick_next_fcfs();
    ReqIter pick_next_sjf();

    // return the size of waiting list.
    int waiting_size() const;

    // print the waiting list and the running list.
    void print_all_requests() const;

    // print the summary of all the finished requests;
    void print_summary() const;

    // return if all requests is completed.
    bool all_requests_completed() const;

    // do the main process of the schedule.
    void schedule(int time);
};
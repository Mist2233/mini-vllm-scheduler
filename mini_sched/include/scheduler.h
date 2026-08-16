#pragma once

#include <deque>
#include "request.h"
#include "block_manager.h"

class Scheduler {
    std::deque<Request> waiting_reqs_;
    std::deque<Request> running_reqs_;
    BlockManager bm_;
    int capacity_;
public:
    Scheduler(int capacity, int bm_size): bm_(bm_size), capacity_(capacity) {}

    bool add_request(const Request& req);

    int waiting_size() const;
    
    void print_waiting_and_running() const;

    void schedule();
};
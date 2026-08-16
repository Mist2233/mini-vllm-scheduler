#pragma once

#include "request.h"
#include <vector>

class BlockManager {
    int total_block_num_;
    int free_block_num_;
    std::vector<bool> block_frees_;
public:
    // allocate a free block for a request and return its id;
    int allocate();

    bool allocate_request_block(Request& req);

    // free a block with target id;
    void free(int block_id);

    // return the free block nums.
    int free_block_num() const;
    
    // free all blocks occupied by a request.
    void free_request_block(const Request& req);

    // constructor;
    BlockManager(int n): total_block_num_(n), free_block_num_(n), block_frees_(n, true) {}
};
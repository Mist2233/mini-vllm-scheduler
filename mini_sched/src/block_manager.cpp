#include "block_manager.h"
#include <iostream>
#include <iterator>
#include <vector>

int BlockManager::allocate() {
    for (int i = 0; i < total_block_num_; i++) {
        if (block_frees_[i]) {
            block_frees_[i] = false;
            free_block_num_--;
            return i;
        }
    }

    // no free blocks, return -1;
    std::cout << "No free blocks." << std::endl;
    return -1;
}

void BlockManager::free(int block_id) {
    if (block_id < 0 || block_id >= total_block_num_) {
        std::cout << "Invalid block id." << std::endl;
        return;
    }

    if (block_frees_[block_id]) {
        std::cout << "This block is already free." << std::endl;
        return;
    }

    block_frees_[block_id] = true;
    free_block_num_++;
}

int BlockManager::free_block_num() const { return free_block_num_; }

void BlockManager::free_request_block(Request& req) {
    // free all the blocks in req.block_table_.
    for (auto block_id : req.block_table_) {
        free(block_id);
    }
    req.block_table_ = std::vector<int>();
}

bool BlockManager::allocate_request_block(Request& req) {
    int cnt = 0;
    int target = req.missing_block_num();

    std::vector<int> block_table;
    for (int i = 0; i < total_block_num_; i++) {
        if (cnt == target) {
            for (auto idx : block_table) {
                block_frees_[idx] = false;
            }
            free_block_num_ -= target;
            req.block_table_.insert(
                req.block_table_.end(),
                std::make_move_iterator(block_table.begin()),
                std::make_move_iterator(block_table.end()));
            return true;
        }

        if (block_frees_[i]) {
            block_table.push_back(i);
            cnt++;
        }
    }

    return false;
}
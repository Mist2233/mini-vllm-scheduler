#pragma once
#include <ostream>
#include <vector>
#include "config.h"
enum class RequestState { PENDING, RUNNING, DONE };

struct Request {
    int id_;
    int arrival_time_;   // 到达时间
    int completion_time_;  // 完成时间
    int prompt_tokens_;  // prompt 的 token 数量
    int max_tokens_;     // 最多总共需要多少个 token
    int num_generated_;  // 已经生成了多少个 token
    RequestState state_;

    std::vector<int> block_table_;

    // 当前总共占多少个token
    int total_tokens() const;
    // 需要多少个 block 来放置这些 token
    int needed_block_num(int tokens_per_block = TOKENS_PER_BLOCK) const;
    // return the number of current occupied blocks, i.e., the size of block table.
    int occupied_block_num() const;
    // return the missing block numbers of this request.
    int missing_block_num() const;

    // return true if the current block is completed.
    bool is_completed() const;

    // 构造函数
    Request(int id, int arrival_time, int prompt_tokens, int max_tokens)
        : id_(id),
          arrival_time_(arrival_time),
          prompt_tokens_(prompt_tokens),
          max_tokens_(max_tokens),
          num_generated_(0),
          state_(RequestState::PENDING) {}
};

std::ostream& operator<<(std::ostream& os, const Request& r);
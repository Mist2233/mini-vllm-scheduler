#include "request.h"
#include "config.h"
#include <format>

int Request::total_tokens() const {
    return prompt_tokens_ + num_generated_; 
}

int Request::needed_block_num(int tokens_per_block) const {
    return (total_tokens() + tokens_per_block - 1) / tokens_per_block;
}

int Request::occupied_block_num() const {
    return block_table_.size();
}

int Request::missing_block_num() const {
    return needed_block_num() - occupied_block_num();
}

bool Request::is_completed() const {
    return (num_generated_ + prompt_tokens_) >= max_tokens_;
}

std::ostream& operator<<(std::ostream& os, const Request& r) {
    os << std::format("Req#{}(prompt={}, generated={})", r.id_, r.prompt_tokens_, r.num_generated_);
    return os;
}
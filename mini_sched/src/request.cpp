#include "request.h"
#include <format>

int Request::total_tokens() const {
    return prompt_tokens_ + num_generated_;
}

int Request::num_blocks_needed(int tokens_per_block) const {
    return (total_tokens() + tokens_per_block - 1) / tokens_per_block;
}

std::ostream& operator<<(std::ostream& os, const Request& r) {
    os << std::format("Req#{}(prompt={}, generated={})", r.id_, r.prompt_tokens_, r.num_generated_);
    return os;
}
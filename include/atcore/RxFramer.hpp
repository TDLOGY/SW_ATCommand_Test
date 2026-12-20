#pragma once

#include "atcore/Types.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace atcore {

class RxFramer {
public:
    std::vector<RxEvent> feed(const uint8_t* data, size_t len);
    void reset();
    void set_expect_prompt(bool expect);
    bool expect_prompt() const { return expect_prompt_; }

private:
    bool expect_prompt_ = false;
    bool skip_space_after_prompt_ = false;
    std::string line_buf_;
    bool collecting_binary_ = false;
    size_t binary_expected_ = 0;
    std::string binary_header_;
    std::vector<uint8_t> binary_buf_;
};

}  // namespace atcore

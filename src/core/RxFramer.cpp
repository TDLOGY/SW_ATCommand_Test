#include "atcore/RxFramer.hpp"

#include <cstdlib>
#include <string_view>

namespace atcore {

namespace {

constexpr size_t kMaxBinaryBlockSize = 65536;
constexpr size_t kMaxLineBufferSize = 16384;

bool try_parse_ciprxget_2_length(std::string_view line, size_t& out_len) {
    constexpr std::string_view kPrefix = "+CIPRXGET: 2,0,";
    auto pos = line.find(kPrefix);
    if (pos == std::string_view::npos) return false;
    auto rest = line.substr(pos + kPrefix.size());
    size_t idx = 0;
    while (idx < rest.size() && rest[idx] == ' ') ++idx;
    size_t start = idx;
    while (idx < rest.size() && rest[idx] >= '0' && rest[idx] <= '9') ++idx;
    if (idx == start) return false;
    unsigned long val = std::strtoul(std::string(rest.substr(start, idx - start)).c_str(), nullptr, 10);
    if (val == 0 || val > kMaxBinaryBlockSize) return false;
    out_len = static_cast<size_t>(val);
    return true;
}

}  // namespace

void RxFramer::reset() {
    skip_space_after_prompt_ = false;
    line_buf_.clear();
    collecting_binary_ = false;
    binary_expected_ = 0;
    binary_header_.clear();
    binary_buf_.clear();
}

void RxFramer::set_expect_prompt(bool expect) {
    expect_prompt_ = expect;
}

std::vector<RxEvent> RxFramer::feed(const uint8_t* data, size_t len) {
    std::vector<RxEvent> events;
    if (!data || len == 0) return events;

    for (size_t i = 0; i < len; ++i) {
        const uint8_t byte = data[i];

        if (collecting_binary_) {
            binary_buf_.push_back(byte);
            if (binary_buf_.size() >= binary_expected_) {
                RxEvent ev;
                ev.kind = RxEvent::Kind::BinaryBlock;
                ev.text = std::move(binary_header_);
                ev.binary = std::move(binary_buf_);
                events.push_back(std::move(ev));
                collecting_binary_ = false;
                binary_expected_ = 0;
                binary_header_.clear();
                binary_buf_.clear();
            }
            continue;
        }

        if (skip_space_after_prompt_) {
            skip_space_after_prompt_ = false;
            if (byte == ' ') {
                continue;
            }
        }

        if (byte == '\r') {
            continue;
        }

        if (byte == '\n') {
            if (!line_buf_.empty()) {
                size_t bin_len = 0;
                if (try_parse_ciprxget_2_length(line_buf_, bin_len)) {
                    collecting_binary_ = true;
                    binary_expected_ = bin_len;
                    binary_header_ = std::move(line_buf_);
                    binary_buf_.clear();
                    binary_buf_.reserve(bin_len);
                } else {
                    RxEvent ev;
                    ev.kind = RxEvent::Kind::Line;
                    ev.text = std::move(line_buf_);
                    events.push_back(std::move(ev));
                }
                line_buf_.clear();
            }
            continue;
        }

        if (line_buf_.size() >= kMaxLineBufferSize) {
            RxEvent ev;
            ev.kind = RxEvent::Kind::Line;
            ev.text = std::move(line_buf_);
            events.push_back(std::move(ev));
            line_buf_.clear();
        }
        line_buf_.push_back(static_cast<char>(byte));

        if (expect_prompt_ && (line_buf_ == ">" || line_buf_ == "> ")) {
            RxEvent ev;
            ev.kind = RxEvent::Kind::Prompt;
            ev.text = ">";
            events.push_back(std::move(ev));
            line_buf_.clear();
            skip_space_after_prompt_ = true;
        }
    }

    return events;
}

}  // namespace atcore

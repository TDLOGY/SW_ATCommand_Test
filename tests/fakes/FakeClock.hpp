#pragma once

#include "atcore/Interfaces.hpp"

#include <cstdint>
#include <string>

namespace testfakes {

class FakeClock : public atcore::IClock {
public:
    int64_t now_ms() const override { return now_; }

    std::string format_csv_timestamp() const override { return csv_timestamp_; }

    void advance(int64_t ms) { now_ += ms; }
    void set_now(int64_t ms) { now_ = ms; }
    void set_csv_timestamp(std::string ts) { csv_timestamp_ = std::move(ts); }

private:
    int64_t now_ = 0;
    std::string csv_timestamp_ = "12/20/2026 4:55 PM";
};

}  // namespace testfakes

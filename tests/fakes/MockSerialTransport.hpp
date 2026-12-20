#pragma once

#include "atcore/Interfaces.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace testfakes {

class MockSerialTransport : public atcore::ISerialTransport {
public:
    bool open(const std::string& port, int baudrate) override {
        last_port = port;
        last_baud = baudrate;
        open_ = !fail_open;
        return open_;
    }

    void close() override { open_ = false; }
    bool is_open() const override { return open_; }

    bool write(const uint8_t* data, size_t len) override {
        if (!open_ || fail_write) return false;
        tx_bytes.emplace_back(data, data + len);
        tx_text.emplace_back(reinterpret_cast<const char*>(data), len);
        return true;
    }

    void set_rx_callback(RxCallback cb) override { rx_cb_ = std::move(cb); }
    void flush_rx() override { ++flush_count; }

    void inject_rx(std::string_view text) {
        if (rx_cb_) {
            rx_cb_(reinterpret_cast<const uint8_t*>(text.data()), text.size());
        }
    }

    void inject_rx_bytes(const std::vector<uint8_t>& bytes) {
        if (rx_cb_) {
            rx_cb_(bytes.data(), bytes.size());
        }
    }

    std::string last_tx_text() const {
        return tx_text.empty() ? std::string{} : tx_text.back();
    }

    void clear_tx() {
        tx_bytes.clear();
        tx_text.clear();
    }

    void force_open(bool value) { open_ = value; }

    bool fail_open = false;
    bool fail_write = false;
    int flush_count = 0;
    std::string last_port;
    int last_baud = 0;
    std::vector<std::vector<uint8_t>> tx_bytes;
    std::vector<std::string> tx_text;

private:
    bool open_ = true;
    RxCallback rx_cb_;
};

}  // namespace testfakes

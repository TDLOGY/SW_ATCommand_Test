#pragma once

#include "atcore/Types.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace atcore {

class ISerialTransport {
public:
    using RxCallback = std::function<void(const uint8_t* data, size_t len)>;

    virtual ~ISerialTransport() = default;
    virtual bool open(const std::string& port, int baudrate) = 0;
    virtual void close() = 0;
    virtual bool is_open() const = 0;
    virtual bool write(const uint8_t* data, size_t len) = 0;
    virtual void set_rx_callback(RxCallback cb) = 0;
    virtual void flush_rx() = 0;
    virtual bool set_dtr(bool /*enable*/) { return false; }
    virtual bool set_rts(bool /*enable*/) { return false; }
};

class IClock {
public:
    virtual ~IClock() = default;
    virtual int64_t now_ms() const = 0;
    virtual std::string format_csv_timestamp() const = 0;
};

class IFileSystem {
public:
    virtual ~IFileSystem() = default;
    virtual bool exists(const std::string& path) const = 0;
    virtual std::optional<std::string> read_text(const std::string& path) const = 0;
    virtual bool write_text(const std::string& path, const std::string& content) = 0;
    virtual bool append_text(const std::string& path, const std::string& content) = 0;
};

class ILogSink {
public:
    virtual ~ILogSink() = default;
    virtual void log(LogLevel level, std::string_view message) = 0;
};

}  // namespace atcore

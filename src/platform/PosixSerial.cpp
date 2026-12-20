#ifndef _WIN32

#include "atplatform/Platform.hpp"

#include <atomic>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <fstream>
#include <mutex>
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <thread>
#include <unistd.h>

namespace atplatform {

namespace {

std::string read_small_sysfs(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) return {};
    std::string line;
    std::getline(ifs, line);
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n' || line.back() == ' ')) {
        line.pop_back();
    }
    return line;
}

speed_t to_termios_baud(int baudrate) {
    switch (baudrate) {
        case 9600:   return B9600;
        case 19200:  return B19200;
        case 38400:  return B38400;
        case 57600:  return B57600;
        case 115200: return B115200;
        case 230400: return B230400;
#ifdef B460800
        case 460800: return B460800;
#endif
#ifdef B921600
        case 921600: return B921600;
#endif
        default:     return B115200;
    }
}

class PosixSerialTransport : public atcore::ISerialTransport {
public:
    ~PosixSerialTransport() override { close(); }

    bool open(const std::string& port, int baudrate) override {
        close();
        fd_ = ::open(port.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
        if (fd_ < 0) return false;

        struct termios tty{};
        if (tcgetattr(fd_, &tty) != 0) {
            close();
            return false;
        }
        cfmakeraw(&tty);
        const speed_t speed = to_termios_baud(baudrate);
        cfsetispeed(&tty, speed);
        cfsetospeed(&tty, speed);
        tty.c_cflag |= (CLOCAL | CREAD);
        tty.c_cflag &= ~CSIZE;
        tty.c_cflag |= CS8;
        tty.c_cflag &= ~PARENB;
        tty.c_cflag &= ~CSTOPB;
        tty.c_cflag &= ~CRTSCTS;
        tty.c_cc[VMIN] = 0;
        tty.c_cc[VTIME] = 1;

        if (tcsetattr(fd_, TCSANOW, &tty) != 0) {
            close();
            return false;
        }
        tcflush(fd_, TCIOFLUSH);

        running_ = true;
        rx_thread_ = std::thread([this]() { rx_loop(); });
        return true;
    }

    void close() override {
        running_ = false;
        if (rx_thread_.joinable()) {
            rx_thread_.join();
        }
        std::lock_guard<std::mutex> lock(write_mutex_);
        if (fd_ >= 0) {
            tcflush(fd_, TCIOFLUSH);
            ::close(fd_);
            fd_ = -1;
        }
    }

    bool is_open() const override { return fd_ >= 0 && running_; }

    bool write(const uint8_t* data, size_t len) override {
        std::lock_guard<std::mutex> lock(write_mutex_);
        if (fd_ < 0 || !data || len == 0) return false;
        size_t sent = 0;
        while (sent < len) {
            ssize_t n = ::write(fd_, data + sent, len - sent);
            if (n > 0) {
                sent += static_cast<size_t>(n);
            } else if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                struct pollfd pfd{};
                pfd.fd = fd_;
                pfd.events = POLLOUT;
                if (::poll(&pfd, 1, 200) <= 0) return false;
            } else {
                return false;
            }
        }
        return true;
    }

    void set_rx_callback(RxCallback cb) override {
        std::lock_guard<std::mutex> lock(cb_mutex_);
        rx_cb_ = std::move(cb);
    }

    void flush_rx() override {
        std::lock_guard<std::mutex> lock(write_mutex_);
        if (fd_ >= 0) tcflush(fd_, TCIFLUSH);
    }

    bool set_dtr(bool enable) override {
        std::lock_guard<std::mutex> lock(write_mutex_);
        if (fd_ < 0) return false;
        int status = 0;
        if (::ioctl(fd_, TIOCMGET, &status) != 0) return false;
        if (enable) status |= TIOCM_DTR;
        else status &= ~TIOCM_DTR;
        return ::ioctl(fd_, TIOCMSET, &status) == 0;
    }

    bool set_rts(bool enable) override {
        std::lock_guard<std::mutex> lock(write_mutex_);
        if (fd_ < 0) return false;
        int status = 0;
        if (::ioctl(fd_, TIOCMGET, &status) != 0) return false;
        if (enable) status |= TIOCM_RTS;
        else status &= ~TIOCM_RTS;
        return ::ioctl(fd_, TIOCMSET, &status) == 0;
    }

private:
    void rx_loop() {
        uint8_t buf[512];
        while (running_) {
            struct pollfd pfd{};
            pfd.fd = fd_;
            pfd.events = POLLIN;
            int rc = ::poll(&pfd, 1, 50);
            if (rc > 0) {
                if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) {
                    break;
                }
                if (pfd.revents & POLLIN) {
                    ssize_t n = ::read(fd_, buf, sizeof(buf));
                    if (n > 0) {
                        RxCallback cb;
                        {
                            std::lock_guard<std::mutex> lock(cb_mutex_);
                            cb = rx_cb_;
                        }
                        if (cb) cb(buf, static_cast<size_t>(n));
                    }
                }
            } else if (rc < 0 && errno != EINTR) {
                break;
            }
        }
    }

    int fd_ = -1;
    std::atomic<bool> running_{false};
    std::thread rx_thread_;
    std::mutex write_mutex_;
    std::mutex cb_mutex_;
    RxCallback rx_cb_;
};

}  // namespace

std::vector<SerialPortInfo> enumerate_serial_ports() {
    std::vector<SerialPortInfo> ports;
    DIR* dir = ::opendir("/dev");
    if (!dir) return ports;

    while (struct dirent* entry = ::readdir(dir)) {
        std::string name(entry->d_name);
        if (name.rfind("ttyUSB", 0) == 0 || name.rfind("ttyACM", 0) == 0 || name.rfind("ttyS", 0) == 0) {
            std::string path = "/dev/" + name;
            std::string product = read_small_sysfs("/sys/class/tty/" + name + "/device/../product");
            std::string iface = read_small_sysfs("/sys/class/tty/" + name + "/device/interface");
            std::string desc = path;
            if (!product.empty()) desc += " - " + product;
            if (!iface.empty()) desc += " (" + iface + ")";
            ports.push_back({path, desc});
        }
    }

    ::closedir(dir);
    return ports;
}

std::unique_ptr<atcore::ISerialTransport> create_serial_transport() {
    return std::make_unique<PosixSerialTransport>();
}

}  // namespace atplatform

#endif  // !_WIN32

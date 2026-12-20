#ifdef _WIN32

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#include "atplatform/Platform.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <devguid.h>
#include <setupapi.h>

#include <atomic>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace atplatform {

namespace {

std::string extract_com_name(const std::string& friendly) {
    auto pos = friendly.rfind("(COM");
    if (pos == std::string::npos) return {};
    auto end = friendly.find(')', pos);
    if (end == std::string::npos) return {};
    return friendly.substr(pos + 1, end - pos - 1);
}

void close_handle_if_valid(HANDLE& h) {
    if (h != nullptr && h != INVALID_HANDLE_VALUE) {
        CloseHandle(h);
        h = nullptr;
    }
}

class Win32SerialTransport : public atcore::ISerialTransport {
public:
    ~Win32SerialTransport() override { close(); }

    bool open(const std::string& port, int baudrate) override {
        close();

        const std::string dev_path = (port.rfind("\\\\.\\", 0) == 0) ? port : ("\\\\.\\" + port);
        // Open with FILE_FLAG_OVERLAPPED so ReadFile, WriteFile, and CloseHandle never block the UI thread.
        handle_ = CreateFileA(
            dev_path.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            0,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED,
            nullptr);

        if (handle_ == INVALID_HANDLE_VALUE) {
            return false;
        }

        DCB dcb{};
        dcb.DCBlength = sizeof(DCB);
        if (!GetCommState(handle_, &dcb)) {
            close();
            return false;
        }
        dcb.BaudRate = static_cast<DWORD>(baudrate);
        dcb.ByteSize = 8;
        dcb.StopBits = ONESTOPBIT;
        dcb.Parity = NOPARITY;
        dcb.fBinary = TRUE;
        dcb.fParity = FALSE;
        dcb.fOutxCtsFlow = FALSE;
        dcb.fOutxDsrFlow = FALSE;
        dcb.fDtrControl = DTR_CONTROL_ENABLE;
        dcb.fDsrSensitivity = FALSE;
        dcb.fTXContinueOnXoff = TRUE;
        dcb.fOutX = FALSE;
        dcb.fInX = FALSE;
        dcb.fErrorChar = FALSE;
        dcb.fNull = FALSE;
        dcb.fRtsControl = RTS_CONTROL_ENABLE;
        dcb.fAbortOnError = FALSE;
        if (!SetCommState(handle_, &dcb)) {
            close();
            return false;
        }

        COMMTIMEOUTS timeouts{};
        timeouts.ReadIntervalTimeout = 10;
        timeouts.ReadTotalTimeoutMultiplier = 0;
        timeouts.ReadTotalTimeoutConstant = 25;
        timeouts.WriteTotalTimeoutMultiplier = 0;
        timeouts.WriteTotalTimeoutConstant = 500;
        SetCommTimeouts(handle_, &timeouts);

        stop_event_ = CreateEventA(nullptr, TRUE, FALSE, nullptr);
        rx_event_ = CreateEventA(nullptr, TRUE, FALSE, nullptr);
        tx_event_ = CreateEventA(nullptr, FALSE, FALSE, nullptr);
        tx_ov_event_ = CreateEventA(nullptr, TRUE, FALSE, nullptr);

        if (!stop_event_ || !rx_event_ || !tx_event_ || !tx_ov_event_) {
            close();
            return false;
        }

        PurgeComm(handle_, PURGE_RXABORT | PURGE_TXABORT | PURGE_RXCLEAR | PURGE_TXCLEAR);

        running_ = true;
        rx_thread_ = std::thread([this]() { rx_loop(); });
        tx_thread_ = std::thread([this]() { tx_loop(); });
        return true;
    }

    void close() override {
        running_ = false;
        if (stop_event_) {
            SetEvent(stop_event_);
        }
        if (handle_ != INVALID_HANDLE_VALUE) {
            PurgeComm(handle_, PURGE_RXABORT | PURGE_TXABORT | PURGE_RXCLEAR | PURGE_TXCLEAR);
            CancelIoEx(handle_, nullptr);
        }
        if (rx_thread_.joinable()) {
            rx_thread_.join();
        }
        if (tx_thread_.joinable()) {
            tx_thread_.join();
        }

        {
            std::lock_guard<std::mutex> lock(tx_mutex_);
            tx_queue_ = {};
        }

        if (handle_ != INVALID_HANDLE_VALUE) {
            // Do NOT deassert DTR/RTS on close: USB CDC/SIMCOM HS-USB ports can stall on immediate reopen.
            PurgeComm(handle_, PURGE_RXCLEAR | PURGE_TXCLEAR);
            CloseHandle(handle_);
            handle_ = INVALID_HANDLE_VALUE;
        }

        close_handle_if_valid(stop_event_);
        close_handle_if_valid(rx_event_);
        close_handle_if_valid(tx_event_);
        close_handle_if_valid(tx_ov_event_);
    }

    bool is_open() const override {
        return handle_ != INVALID_HANDLE_VALUE && running_;
    }

    bool write(const uint8_t* data, size_t len) override {
        if (!is_open() || !data || len == 0) return false;
        {
            std::lock_guard<std::mutex> lock(tx_mutex_);
            tx_queue_.emplace(data, data + len);
        }
        if (tx_event_) {
            SetEvent(tx_event_);
        }
        return true;
    }

    void set_rx_callback(RxCallback cb) override {
        std::lock_guard<std::mutex> lock(cb_mutex_);
        rx_cb_ = std::move(cb);
    }

    void flush_rx() override {
        if (is_open()) {
            PurgeComm(handle_, PURGE_RXCLEAR);
        }
    }

    bool set_dtr(bool enable) override {
        if (!is_open()) return false;
        return EscapeCommFunction(handle_, enable ? SETDTR : CLRDTR) != 0;
    }

    bool set_rts(bool enable) override {
        if (!is_open()) return false;
        return EscapeCommFunction(handle_, enable ? SETRTS : CLRRTS) != 0;
    }

private:
    void rx_loop() {
        uint8_t buf[512];
        HANDLE wait_handles[2] = {stop_event_, rx_event_};

        while (running_) {
            if (handle_ == INVALID_HANDLE_VALUE) break;
            ResetEvent(rx_event_);

            OVERLAPPED ov{};
            ov.hEvent = rx_event_;
            DWORD bytes_read = 0;

            BOOL ok = ReadFile(handle_, buf, sizeof(buf), &bytes_read, &ov);
            if (!ok) {
                const DWORD err = GetLastError();
                if (err == ERROR_IO_PENDING) {
                    const DWORD wait_res = WaitForMultipleObjects(2, wait_handles, FALSE, INFINITE);
                    if (wait_res == WAIT_OBJECT_0 || !running_) {
                        CancelIoEx(handle_, &ov);
                        WaitForSingleObject(ov.hEvent, 200);
                        GetOverlappedResult(handle_, &ov, &bytes_read, FALSE);
                        break;
                    }
                    if (wait_res != WAIT_OBJECT_0 + 1) {
                        break;
                    }
                    if (!GetOverlappedResult(handle_, &ov, &bytes_read, FALSE)) {
                        const DWORD ov_err = GetLastError();
                        if (ov_err == ERROR_OPERATION_ABORTED) break;
                        continue;
                    }
                } else if (err == ERROR_OPERATION_ABORTED) {
                    break;
                } else {
                    Sleep(5);
                    continue;
                }
            }

            if (bytes_read > 0) {
                RxCallback cb;
                {
                    std::lock_guard<std::mutex> lock(cb_mutex_);
                    cb = rx_cb_;
                }
                if (cb) cb(buf, bytes_read);
            }
        }
    }

    void tx_loop() {
        HANDLE wait_handles[2] = {stop_event_, tx_event_};
        HANDLE ov_wait_handles[2] = {stop_event_, tx_ov_event_};

        while (running_) {
            const DWORD wait_res = WaitForMultipleObjects(2, wait_handles, FALSE, INFINITE);
            if (wait_res == WAIT_OBJECT_0 || !running_) break;
            if (wait_res != WAIT_OBJECT_0 + 1) break;

            for (;;) {
                std::vector<uint8_t> chunk;
                {
                    std::lock_guard<std::mutex> lock(tx_mutex_);
                    if (tx_queue_.empty()) break;
                    chunk = std::move(tx_queue_.front());
                    tx_queue_.pop();
                }

                size_t total_written = 0;
                while (total_written < chunk.size() && running_) {
                    ResetEvent(tx_ov_event_);
                    OVERLAPPED ov{};
                    ov.hEvent = tx_ov_event_;
                    DWORD written = 0;

                    BOOL ok = WriteFile(
                        handle_,
                        chunk.data() + total_written,
                        static_cast<DWORD>(chunk.size() - total_written),
                        &written,
                        &ov);

                    if (!ok) {
                        const DWORD err = GetLastError();
                        if (err == ERROR_IO_PENDING) {
                            const DWORD wres = WaitForMultipleObjects(2, ov_wait_handles, FALSE, 1000);
                            if (wres == WAIT_OBJECT_0 || !running_) {
                                CancelIoEx(handle_, &ov);
                                WaitForSingleObject(ov.hEvent, 200);
                                GetOverlappedResult(handle_, &ov, &written, FALSE);
                                return;
                            }
                            if (wres != WAIT_OBJECT_0 + 1) {
                                CancelIoEx(handle_, &ov);
                                WaitForSingleObject(ov.hEvent, 200);
                                GetOverlappedResult(handle_, &ov, &written, FALSE);
                                break;
                            }
                            if (!GetOverlappedResult(handle_, &ov, &written, FALSE)) {
                                break;
                            }
                        } else {
                            break;
                        }
                    }

                    if (written == 0) break;
                    total_written += written;
                }
            }
        }
    }

    HANDLE handle_ = INVALID_HANDLE_VALUE;
    HANDLE stop_event_ = nullptr;
    HANDLE rx_event_ = nullptr;
    HANDLE tx_event_ = nullptr;
    HANDLE tx_ov_event_ = nullptr;

    std::atomic<bool> running_{false};
    std::thread rx_thread_;
    std::thread tx_thread_;

    std::mutex tx_mutex_;
    std::queue<std::vector<uint8_t>> tx_queue_;

    std::mutex cb_mutex_;
    RxCallback rx_cb_;
};

}  // namespace

std::vector<SerialPortInfo> enumerate_serial_ports() {
    std::vector<SerialPortInfo> ports;
    HDEVINFO dev_info = SetupDiGetClassDevsA(
        &GUID_DEVCLASS_PORTS, nullptr, nullptr, DIGCF_PRESENT);
    if (dev_info == INVALID_HANDLE_VALUE) return ports;

    SP_DEVINFO_DATA data{};
    data.cbSize = sizeof(SP_DEVINFO_DATA);
    for (DWORD i = 0; SetupDiEnumDeviceInfo(dev_info, i, &data); ++i) {
        char buf[512]{};
        DWORD size = 0;
        if (SetupDiGetDeviceRegistryPropertyA(
                dev_info, &data, SPDRP_FRIENDLYNAME, nullptr,
                reinterpret_cast<PBYTE>(buf), sizeof(buf) - 1, &size)) {
            std::string desc(buf);
            std::string name = extract_com_name(desc);
            if (!name.empty()) {
                ports.push_back({std::move(name), std::move(desc)});
            }
        }
    }

    SetupDiDestroyDeviceInfoList(dev_info);
    return ports;
}

std::unique_ptr<atcore::ISerialTransport> create_serial_transport() {
    return std::make_unique<Win32SerialTransport>();
}

}  // namespace atplatform

#endif  // _WIN32

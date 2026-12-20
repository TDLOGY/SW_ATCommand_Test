#include "atplatform/Platform.hpp"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace atplatform {

int64_t SteadyClock::now_ms() const {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

std::string SteadyClock::format_csv_timestamp() const {
    const auto now = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm local_tm{};
#ifdef _WIN32
    localtime_s(&local_tm, &tt);
#else
    localtime_r(&tt, &local_tm);
#endif
    const int hour24 = local_tm.tm_hour;
    const bool pm = hour24 >= 12;
    int hour12 = hour24 % 12;
    if (hour12 == 0) hour12 = 12;

    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << (local_tm.tm_mon + 1) << '/'
        << std::setw(2) << local_tm.tm_mday << '/'
        << (local_tm.tm_year + 1900) << ' '
        << hour12 << ':'
        << std::setw(2) << local_tm.tm_min << ' '
        << (pm ? "pm" : "am");
    return oss.str();
}

bool StdFileSystem::exists(const std::string& path) const {
    std::error_code ec;
    return std::filesystem::exists(path, ec);
}

std::optional<std::string> StdFileSystem::read_text(const std::string& path) const {
    std::ifstream ifs(path, std::ios::in | std::ios::binary);
    if (!ifs.is_open()) return std::nullopt;
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

bool StdFileSystem::write_text(const std::string& path, const std::string& content) {
    std::ofstream ofs(path, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) return false;
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    return ofs.good();
}

bool StdFileSystem::append_text(const std::string& path, const std::string& content) {
    std::ofstream ofs(path, std::ios::out | std::ios::binary | std::ios::app);
    if (!ofs.is_open()) return false;
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    return ofs.good();
}

}  // namespace atplatform

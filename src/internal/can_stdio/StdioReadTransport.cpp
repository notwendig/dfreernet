/**
 * @file StdioReadTransport.cpp
 * @brief Line-oriented can transport restricted to the repository read policy.
 */
#include "StdioReadTransport.h"
#include "functions.h"

namespace rnet::detail_can_stdio {
std::string StdioReadTransport::record(const char *prefix, const CanFrame &frame) {
    std::ostringstream out;
    out << prefix << ' ' << std::hex << std::uppercase << frame.id << '#';
    for (auto byte : frame.data)
        out << std::setw(2) << std::setfill('0') << unsigned(byte);
    return out.str();
}

StdioReadTransport::StdioReadTransport(const std::filesystem::path &log) : log_(log) {
    if (!log_)
        throw std::runtime_error("Cannot open stdio read log");
    const int flags = fcntl(STDIN_FILENO, F_GETFL);
    if (flags < 0 || fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK) < 0)
        throw std::runtime_error("Cannot configure stdio read input");
}

void StdioReadTransport::send(const CanFrame &frame) {
    if (!repository_read_allowed(frame.id, frame.data.data(), frame.data.size()))
        throw std::runtime_error("Frame outside read-only stdio policy");
    const auto line = record("TX", frame);
    std::cout << line << std::endl;
    if (!std::cout)
        throw std::runtime_error("Stdio read output closed");
    log_ << line << '\n';
    log_.flush();
}

bool StdioReadTransport::receive(CanFrame &frame, unsigned timeout_ms) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    for (;;) {
        const auto newline = input_.find('\n');
        if (newline != std::string::npos) {
            auto line = input_.substr(0, newline);
            input_.erase(0, newline + 1);
            const auto hash = line.find('#');
            if (line.rfind("RX ", 0) != 0 || hash < 4 || hash > 11 || hash == std::string::npos ||
                line.size() - hash - 1 > 16 || (line.size() - hash - 1) % 2)
                throw std::runtime_error("Invalid stdio CAN record");
            const auto id = line.substr(3, hash - 3), payload = line.substr(hash + 1);
            if (id.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos ||
                payload.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)
                throw std::runtime_error("Invalid stdio CAN hex");
            frame.id = std::stoul(id, nullptr, 16);
            if (frame.id > 0x1fffffff)
                throw std::runtime_error("Invalid stdio CAN ID");
            frame.data.clear();
            for (std::size_t i = 0; i < payload.size(); i += 2)
                frame.data.push_back(std::stoul(payload.substr(i, 2), nullptr, 16));
            log_ << record("RX", frame) << '\n';
            log_.flush();
            return true;
        }
        const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
                                   end - std::chrono::steady_clock::now())
                                   .count();
        if (remaining <= 0)
            return false;
        pollfd fd{STDIN_FILENO, POLLIN, 0};
        const int ready = poll(&fd, 1, int(remaining));
        if (ready < 0 && errno == EINTR)
            return false;
        if (ready < 0 || fd.revents & (POLLERR | POLLNVAL))
            throw std::runtime_error("Stdio read transport failed");
        if (!ready)
            return false;
        char data[4096];
        const auto count = read(STDIN_FILENO, data, sizeof(data));
        if (count == 0)
            throw std::runtime_error("Stdio read input closed");
        if (count < 0 && (errno == EAGAIN || errno == EINTR))
            continue;
        if (count < 0)
            throw std::runtime_error("Stdio read input failed");
        input_.append(data, std::size_t(count));
        if (input_.size() > 65536)
            throw std::runtime_error("Stdio read buffer exceeded");
    }
}
} // namespace rnet::detail_can_stdio

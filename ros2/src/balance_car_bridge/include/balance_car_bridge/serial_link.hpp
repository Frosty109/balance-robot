#pragma once

#include <cstddef>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <system_error>

namespace balance_car::bridge
{

// Exclusive, nonblocking owner of the car's serial port
class SerialLink
{
public:
    // Pseudo-terminals in tests have no modem lines, so they need leave.
    enum class ControlLines
    {
        set_run_levels,
        leave
    };

    // O_RDONLY descriptor: the kernel refuses any write, so observe mode cannot send bytes.
    [[nodiscard]] static std::expected<SerialLink, std::error_code>
    open_read_only(const std::string& path, ControlLines lines = ControlLines::set_run_levels);

    // Control mode: the bridge sends $M frames and the arm/disarm bytes.
    [[nodiscard]] static std::expected<SerialLink, std::error_code>
    open_read_write(const std::string& path, ControlLines lines = ControlLines::set_run_levels);

    // Every byte or an error; a full kernel buffer is an error, never a wait.
    [[nodiscard]] std::expected<void, std::error_code> write_all(std::string_view bytes) noexcept;

    SerialLink(SerialLink&& other) noexcept;
    SerialLink& operator=(SerialLink&& other) noexcept;
    SerialLink(const SerialLink&) = delete;
    SerialLink& operator=(const SerialLink&) = delete;
    ~SerialLink();

    // Bytes read, or 0 when nothing is waiting; an error if the port failed or hung up.
    [[nodiscard]] std::expected<std::size_t, std::error_code>
    read_some(std::span<char> buffer) noexcept;

    [[nodiscard]] int native_handle() const noexcept { return fd_; }

private:
    explicit SerialLink(int fd) noexcept : fd_ {fd} {}
    static std::expected<SerialLink, std::error_code>
    open_with(const std::string& path, int access, ControlLines lines);

    void close() noexcept;

    int fd_ {-1};
};

}  // namespace balance_car::bridge

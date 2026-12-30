#ifndef SHIFT_RHI_PROCESS_HPP
#define SHIFT_RHI_PROCESS_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace Shift::Samples {
    enum class EProcessEnd { Exited, TimedOut, NotStarted };

    struct ProcessResult {
        EProcessEnd end = EProcessEnd::NotStarted;
        uint32_t exitCode = 0;
    };

    //! Runs this same executable again and waits for it, the child prints to the same console
    [[nodiscard]] ProcessResult RunSelf(const std::vector<std::string>& arguments, uint32_t timeoutMs);

    //! A crash or assert ends the process instead of opening a dialog that waits for a click
    void DisableCrashDialogs();
} // Shift::Samples

#endif //SHIFT_RHI_PROCESS_HPP

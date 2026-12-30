#include "Process.hpp"

#ifdef _WIN32
#include <crtdbg.h>
#include <csignal>
#include <cstdlib>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <chrono>
#include <csignal>
#include <filesystem>
#include <system_error>
#include <thread>

#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;
#endif

namespace Shift::Samples {
#ifdef _WIN32
    ProcessResult RunSelf(const std::vector<std::string>& arguments, uint32_t timeoutMs) {
        char path[MAX_PATH]{};
        const DWORD length = GetModuleFileNameA(nullptr, path, MAX_PATH);
        if (length == 0 || length == MAX_PATH) {
            return {};
        }

        std::string command = "\"" + std::string(path) + "\"";
        for (const std::string& argument : arguments) {
            command += " " + argument;
        }
        STARTUPINFOA startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        //! Inherit handles, so redirected output (CLion, ctest) still gets the child's logs
        if (!CreateProcessA(path, command.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &startup, &process)) {
            return {};
        }

        ProcessResult result{.end = EProcessEnd::Exited};
        if (WaitForSingleObject(process.hProcess, timeoutMs) != WAIT_OBJECT_0) {
            result.end = EProcessEnd::TimedOut;
            TerminateProcess(process.hProcess, 1);
            WaitForSingleObject(process.hProcess, INFINITE);
        }
        DWORD exitCode = 0;
        GetExitCodeProcess(process.hProcess, &exitCode);
        result.exitCode = exitCode;

        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return result;
    }

    void DisableCrashDialogs() {
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
        _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
        for (const int type : {_CRT_WARN, _CRT_ERROR, _CRT_ASSERT}) {
            _CrtSetReportMode(type, _CRTDBG_MODE_FILE);
            _CrtSetReportFile(type, _CRTDBG_FILE_STDERR);
        }
        //! Skips the D3D12 live object dump at exit, it buries the assert message
        std::signal(SIGABRT, [](int) { TerminateProcess(GetCurrentProcess(), 3); });
    }
#else
    //! UNTESTED on Linux (I feel like this is shit)
    ProcessResult RunSelf(const std::vector<std::string>& arguments, uint32_t timeoutMs) {
        std::error_code ec;
        const std::string path = std::filesystem::read_symlink("/proc/self/exe", ec).string();
        if (ec) {
            return {};
        }

        std::vector<char*> argv{const_cast<char*>(path.c_str())};
        for (const std::string& argument : arguments) {
            argv.push_back(const_cast<char*>(argument.c_str()));
        }
        argv.push_back(nullptr);

        pid_t pid = 0;
        if (posix_spawn(&pid, path.c_str(), nullptr, nullptr, argv.data(), environ) != 0) {
            return {};
        }

        ProcessResult result{.end = EProcessEnd::Exited};
        int status = 0;
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
        //! waitpid has no timeout, so poll
        while (waitpid(pid, &status, WNOHANG) == 0) {
            if (std::chrono::steady_clock::now() >= deadline) {
                result.end = EProcessEnd::TimedOut;
                kill(pid, SIGKILL);
                waitpid(pid, &status, 0);
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        //! 128 + signal is what a shell reports for a crash
        result.exitCode = static_cast<uint32_t>(WIFSIGNALED(status) ? 128 + WTERMSIG(status) : WEXITSTATUS(status));
        return result;
    }

    //! Linux opens none
    void DisableCrashDialogs() {}
#endif
} // Shift::Samples

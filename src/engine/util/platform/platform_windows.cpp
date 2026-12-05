#include "platform.hpp"
//
#ifdef _WIN32
#include <windows.h>
#include <psapi.h> // after windows.h
#include <cstdio>
#pragma comment(lib, "user32.lib")

namespace plt = util::platform;

plt::MemoryUsage plt::getMemoryUsage() {
    PROCESS_MEMORY_COUNTERS_EX pmc{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
        const size_t usedMB =   pmc.WorkingSetSize / 1024 / 1024;
        const size_t reservedMB = pmc.PrivateUsage / 1024 / 1024;
        return plt::MemoryUsage(reservedMB, usedMB);
    }
    return plt::MemoryUsage(0, 0);
}

void plt::Console::setVisible(const bool flag) {
    visible = flag;
    HWND hwnd = GetConsoleWindow();

    if (hwnd == nullptr && flag && AllocConsole()) {
        FILE* dummy = nullptr;
        freopen_s(&dummy, "CONOUT$", "w", stdout);
        freopen_s(&dummy, "CONOUT$", "w", stderr);
        SetConsoleOutputCP(CP_UTF8);

        HANDLE consoleHandle = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD consoleMode = 0;
        if (GetConsoleMode(consoleHandle, &consoleMode))
            SetConsoleMode(consoleHandle, consoleMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);

        hwnd = GetConsoleWindow();
    }

    if (hwnd != nullptr)
        ShowWindow(hwnd, flag ? SW_SHOW : SW_HIDE);
}

#endif

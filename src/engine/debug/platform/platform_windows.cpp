#include "console.hpp"
#include "engine/debug/memory_usage.hpp"
//
#ifdef _WIN32
#include <windows.h>
#include <psapi.h> // after windows.h
#include <cstdio>
#pragma comment(lib, "user32.lib")

debug::MemoryUsage debug::getMemoryUsage() {
    MemoryUsage memory = {};
    PROCESS_MEMORY_COUNTERS_EX pmc{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
        memory.usedMB =   pmc.WorkingSetSize / 1024 / 1024;
        memory.reservedMB = pmc.PrivateUsage / 1024 / 1024;
    }
    return memory;
}

void debug::setConsoleVisible(const bool flag) {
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

bool debug::isConsoleAvailable() {
    if (GetConsoleWindow() == nullptr)
        return false;
    DWORD consoleMode = 0;
    if (!GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &consoleMode))
        return false;
    return _fileno(stdout) >= 0;
}

#endif

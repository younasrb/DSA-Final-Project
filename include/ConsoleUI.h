#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#define IS_ATTY _isatty(_fileno(stdout))
#else
#include <unistd.h>
#define IS_ATTY isatty(fileno(stdout))
#endif

namespace ConsoleUI {

inline bool& colorsEnabled() {
    static bool enabled = false;
    return enabled;
}

inline void init(bool allowColors = true) {
    if (!allowColors || !IS_ATTY) {
        colorsEnabled() = false;
        return;
    }
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            if (SetConsoleMode(hOut, dwMode)) {
                SetConsoleOutputCP(CP_UTF8);
                colorsEnabled() = true;
                return;
            }
        }
    }
    colorsEnabled() = false;
#else
    colorsEnabled() = true;
#endif
}

inline const char* reset()  { return colorsEnabled() ? "\033[0m" : ""; }
inline const char* bold()   { return colorsEnabled() ? "\033[1m" : ""; }
inline const char* red()    { return colorsEnabled() ? "\033[91m" : ""; }
inline const char* green()  { return colorsEnabled() ? "\033[92m" : ""; }
inline const char* yellow() { return colorsEnabled() ? "\033[93m" : ""; }
inline const char* cyan()   { return colorsEnabled() ? "\033[96m" : ""; }
inline const char* gray()   { return colorsEnabled() ? "\033[90m" : ""; }

inline void printBanner(const std::string& title) {
    std::cout << "\n" << cyan() << bold()
              << "+======================================================================+\n"
              << "|  " << std::left << std::setw(68) << title << "|\n"
              << "+======================================================================+"
              << reset() << "\n";
}

inline void printSubHeader(const std::string& title) {
    std::cout << "\n" << cyan() << "--- " << title << " ---" << reset() << "\n";
}

inline std::string occupancyBar(int current, int maxCap, int width = 12) {
    if (maxCap <= 0) return "[------------]";
    double ratio = static_cast<double>(current) / static_cast<double>(maxCap);
    if (ratio < 0.0) ratio = 0.0;
    if (ratio > 1.0) ratio = 1.0;
    int filled = static_cast<int>(ratio * width + 0.5);
    std::string bar = "[";
    for (int i = 0; i < width; ++i) {
        bar += (i < filled) ? '#' : '-';
    }
    bar += "]";
    return bar;
}

inline void pauseForEnter() {
    std::cout << "\n" << gray() << "Press ENTER to return to menu..." << reset();
    std::string dummy;
    std::getline(std::cin, dummy);
}

} // namespace ConsoleUI

#endif

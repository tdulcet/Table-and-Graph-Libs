#pragma once

#include <cstddef>
#include <cwchar>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <unistd.h>
#endif

// Small platform adapter shared by graphs.hpp and tables.hpp.
namespace tglib_platform {
struct terminal_dimensions {
    unsigned short ws_row;
    unsigned short ws_col;
};

inline terminal_dimensions terminal_size() {
    // When stdout is redirected, terminal detection can fail. Use a predictable
    // fallback instead of reading uninitialized dimensions.
    terminal_dimensions result{25, 80};
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info{};
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
        result.ws_row = static_cast<unsigned short>(info.srWindow.Bottom - info.srWindow.Top + 1);
        result.ws_col = static_cast<unsigned short>(info.srWindow.Right - info.srWindow.Left + 1);
    }
#else
    winsize size{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_row && size.ws_col) {
        result.ws_row = size.ws_row;
        result.ws_col = size.ws_col;
    }
#endif
    return result;
}

inline int display_width(const wchar_t* text, std::size_t length) {
#ifdef _WIN32
    // Windows has no POSIX wcswidth. Handle ASCII, combining marks, full-width
    // characters and surrogate pairs; terminal rendering of complex grapheme
    // clusters (e.g. emoji joined by ZWJ) can still vary by terminal.
    int width = 0;
    for (std::size_t i = 0; i < length && text[i] != L'\0'; ++i) {
        const wchar_t ch = text[i];
        if (ch < 32 || (ch >= 0x7f && ch < 0xa0)) return -1;
        if (ch >= 0xd800 && ch <= 0xdbff && i + 1 < length &&
            text[i + 1] >= 0xdc00 && text[i + 1] <= 0xdfff) {
            ++i;
            width += 2;
            continue;
        }
        // Common East Asian wide ranges; Win32's C3_FULLWIDTH alone does
        // not classify every ideograph as double-width.
        const bool wide = (ch >= 0x1100 && ch <= 0x115f) || ch == 0x2329 || ch == 0x232a ||
            (ch >= 0x2e80 && ch <= 0xa4cf && ch != 0x303f) ||
            (ch >= 0xac00 && ch <= 0xd7a3) || (ch >= 0xf900 && ch <= 0xfaff) ||
            (ch >= 0xfe10 && ch <= 0xfe19) || (ch >= 0xfe30 && ch <= 0xfe6f) ||
            (ch >= 0xff00 && ch <= 0xff60) || (ch >= 0xffe0 && ch <= 0xffe6);
        WORD flags = 0;
        if (GetStringTypeW(CT_CTYPE3, &ch, 1, &flags)) {
            if ((flags & C3_NONSPACING) != 0) continue;
            if ((flags & C3_FULLWIDTH) != 0) { width += 2; continue; }
        }
        width += wide ? 2 : 1;
    }
    return width;
#else
    return ::wcswidth(text, length);
#endif
}
}

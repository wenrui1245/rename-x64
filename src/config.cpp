// SPDX-License-Identifier: GPL-3.0-or-later
#include "config.h"
#include "bootstrap_names.hpp"
#include <windows.h>
#include <cstring>
#include <string>
#include <string_view>

namespace Rename {
namespace {
using View = std::wstring_view;
using namespace YR::Bootstrap;

View Trim(View text) {
    constexpr auto space = L" \t\r";
    const auto pos = text.find_first_not_of(space);
    return pos == View::npos ? View{} : text.substr(pos, text.find_last_not_of(space) + 1 - pos);
}

bool Is(View text, std::string_view expected) {
    if (text.size() != expected.size()) return false;
    for (size_t i = 0; i < text.size(); ++i) {
        wchar_t c = text[i];
        if (c > 127 || (c >= 'A' && c <= 'Z' ? c + 32 : c) !=
            (expected[i] >= 'A' && expected[i] <= 'Z' ? expected[i] + 32 : expected[i])) return false;
    }
    return true;
}

template<size_t N> bool Ascii(View text, char (&dst)[N]) {
    if (text.size() >= N) return false;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] > 127) return false;
        dst[i] = static_cast<char>(text[i]);
    }
    dst[text.size()] = 0;
    return true;
}

bool General(View key, View value, YR_BootstrapNamesV1& result) {
    if (Is(key, "WindowTitle")) {
        if (value.size() >= 256) return false;
        static_assert(sizeof(wchar_t) == sizeof(uint16_t));
        if (!value.empty()) std::memcpy(result.window_title, value.data(), value.size()*sizeof(wchar_t));
        result.window_title[value.size()] = 0;
        return true;
    }
    if (Is(key, "FileSuffix")) {
        if (!Ascii(value, result.suffix)) return false;
        for (const char* p = result.suffix; *p; ++p) if (!MarkerChar(*p)) return false;
        return true;
    }
    if (!Is(key, "FallbackToMD")) return false;
    if (Is(value, "yes") || Is(value, "true") || value == L"1") result.flags = YR_NAMES_FALLBACK_MD;
    else if (Is(value, "no") || Is(value, "false") || value == L"0") result.flags = 0;
    else return false;
    return true;
}

bool Override(View key, View value, YR_BootstrapNamesV1& result) {
    // At most one bounded catalog lookup per override, once at startup.
    for (int i = 0; i < YR_NAME_COUNT; ++i) {
        if (Is(key, Specs[i].key))
            return Ascii(value, result.files[i]) && ValidFile(i, result.files[i]);
    }
    return false;
}

bool Parse(View text, YR_BootstrapNamesV1& result, unsigned& number) {
    if (text.find(L'\0') != View::npos) return false;
    enum { None, Options, Files } section = None;
    while (!text.empty()) {
        ++number;
        const auto end = text.find(L'\n');
        auto line = Trim(text.substr(0, end));
        text = end == View::npos ? View{} : text.substr(end + 1);
        if (line.empty() || line.front() == L';' || line.front() == L'#') continue;
        if (line.front() == L'[') {
            line = Trim(line.substr(0, line.find(L';')));
            if (Is(line, "[General]")) section = Options;
            else if (Is(line, "[FileNames]")) section = Files;
            else return false;
            continue;
        }
        const auto equals = line.find(L'=');
        if (section == None || equals == View::npos) return false;
        const auto key = Trim(line.substr(0, equals));
        auto value = Trim(line.substr(equals + 1));
        if (!value.empty() && value.front() == L'"') {
            const auto quote = value.find(L'"', 1);
            if (quote == View::npos) return false;
            auto tail = Trim(value.substr(quote + 1));
            if (!tail.empty() && tail.front() != L';') return false;
            value = value.substr(1, quote - 1);
        } else {
            value = Trim(value.substr(0, value.find(L';')));
        }
        if (!(section == Options ? General(key, value, result) : Override(key, value, result)))
            return false;
    }
    return Valid(result);
}
} // namespace

Result Read(YR_BootstrapNamesV1& names, unsigned& line) {
    names = {};
    names.struct_size = sizeof(names);
    names.flags = YR_NAMES_FALLBACK_MD;
    line = 0;
    // The host has already selected the game root. In particular, the
    // executable and the game data need not be in the same directory.
    const HANDLE handle = CreateFileW(L".\\Rename.ini", GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_FILE_NOT_FOUND ? Result::Missing : Result::Invalid;
    struct File { HANDLE h; ~File() { CloseHandle(h); } } file{handle};
    LARGE_INTEGER length{};
    if (!GetFileSizeEx(handle, &length) || length.QuadPart < 0 || length.QuadPart > 65536) return Result::Invalid;
    const auto size = static_cast<DWORD>(length.QuadPart);
    std::string bytes(size, 0);
    DWORD count{};
    if (!ReadFile(handle, bytes.data(), size, &count, nullptr) || count != size) return Result::Invalid;
    std::wstring text;
    if (bytes.compare(0, 2, "\xff\xfe") == 0) {
        if (size % 2) return Result::Invalid;
        text.resize((size - 2) / 2);
        std::memcpy(text.data(), bytes.data() + 2, size - 2);
    } else if (size) {
        text.resize(size);
        const auto n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(),
            static_cast<int>(size), text.data(), static_cast<int>(size));
        if (!n) return Result::Invalid;
        text.resize(n);
    }
    auto view = View(text);
    if (!view.empty() && view.front() == 0xfeff) view.remove_prefix(1);
    return Parse(view, names, line) ? Result::Loaded : Result::Invalid;
}
} // namespace Rename

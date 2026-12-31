// SPDX-License-Identifier: GPL-3.0-or-later
#include "bootstrap_names.hpp"
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;
namespace {
void Check(bool ok, const char* why) {
    if (!ok) { std::fprintf(stderr, "FAIL %s\n", why); std::exit(1); }
}
struct Output {
    YR_BootstrapNamesV1 names{};
    std::string error;
    int publications{};
};
void __cdecl Log(void* context, const char* text) {
    static_cast<Output*>(context)->error = text;
}
int32_t __cdecl Accept(void* context, const char* name, uint32_t version, const void* data, uint32_t bytes) {
    auto& out = *static_cast<Output*>(context);
    Check(std::string_view(name) == YR_BOOTSTRAP_NAMES_SERVICE && version == 1 &&
        bytes == sizeof(out.names), "service descriptor");
    out.names = *static_cast<const YR_BootstrapNamesV1*>(data);
    ++out.publications;
    return 0;
}
void Write(const std::string& bytes) {
    std::ofstream file("Rename.ini", std::ios::binary | std::ios::trunc);
    file.write(bytes.data(), bytes.size());
    Check(bool(file), "write configuration");
}
Output Run(const fs::path& path, bool invalid = false) {
    const auto dll = LoadLibraryW(path.c_str());
    Check(dll && !GetProcAddress(dll,YR_EXTENSION_QUERY_EXPORT), "load early provider only");
    const auto query = reinterpret_cast<YR_ExtensionQuery>(GetProcAddress(dll, YR_BOOTSTRAP_QUERY_EXPORT));
    const auto services = reinterpret_cast<YR_ExtensionServicesQuery>(GetProcAddress(dll, YR_SERVICES_QUERY_EXPORT));
    Check(query && services && !query(0) && !query(2) && !services(99), "ABI negotiation");
    const auto* api = query(1);
    const auto* hooks = services(1);
    Check(api && hooks && api->start && api->stop && !api->after_logic && hooks->publish, "callbacks");
    Output out;
    void* state{};
    YR_ExtensionHostV1 host{sizeof(host),1,&out,Log};
    YR_ServicesV1 registry{sizeof(registry),1,&out,Accept,nullptr};
    --host.struct_size;
    Check(api->start(&host,&state) && !state, "truncated host rejected");
    ++host.struct_size;
    const auto status = api->start(&host,&state);
    Check(invalid == (status != 0), "configuration status");
    if (invalid) Check(!state && !out.error.empty(), "transactional rejection");
    else {
        --registry.struct_size;
        if (state) Check(hooks->publish(state,&registry) != 0, "truncated registry rejected");
        ++registry.struct_size;
        Check(!hooks->publish(state,&registry), "publish names");
        api->stop(state);
    }
    Check(FreeLibrary(dll) && !GetModuleHandleW(path.c_str()), "early provider unload");
    return out;
}
}
int wmain(int argc, wchar_t** argv) {
    Check(argc == 2,"path to DLL");
    const auto path = fs::absolute(argv[1]);
    const auto old = fs::current_path();
    const auto root = fs::temp_directory_path() / (L"Rename-离线-" + std::to_wstring(GetCurrentProcessId()));
    Check(fs::create_directory(root), "isolated game directory");
    fs::current_path(root);
    Check(!Run(path).publications, "absent INI");
    Write("");
    Check(Run(path).names.flags == YR_NAMES_FALLBACK_MD, "empty INI preserves defaults");
    Write("\xef\xbb\xbf[General]\r\nWindowTitle=\"曙光之战 ; 1.0\" ; comment\r\nFileSuffix=WoD\n"
        "FallbackToMD=no\n[filenames]\nRules=My Rules.ini\nExpand=Patch%02d.mix\n");
    auto out = Run(path);
    Check(out.publications == 1 && !out.names.flags &&
        std::string_view(out.names.suffix) == "WoD" &&
        std::string_view(out.names.files[YR_NAME_RULES]) == "My Rules.ini" &&
        std::string_view(out.names.files[YR_NAME_EXPAND]) == "Patch%02d.mix" &&
        out.names.window_title[0] == L'曙' && out.names.window_title[5] == L';', "UTF-8 INI");
    const std::wstring unicode = L"\xfeff[general]\nWindowTitle=新标题\nFileSuffix=1234567890abcdef";
    Write(std::string(reinterpret_cast<const char*>(unicode.data()), unicode.size()*sizeof(wchar_t)));
    out = Run(path);
    Check(out.names.window_title[0] == L'新' && out.names.flags == YR_NAMES_FALLBACK_MD, "UTF-16LE");
    std::string overrides = "[FileNames]\n";
    for (const auto& spec : YR::Bootstrap::Specs)
        overrides += std::string(spec.key) + "=" + spec.original + "\n";
    Write(overrides);
    out = Run(path);
    for (int i = 0; i < YR_NAME_COUNT; ++i)
        Check(std::string_view(out.names.files[i]) == YR::Bootstrap::Specs[i].original, "all resource keys");
    Write("[General]\nWindowTitle=" + std::string(255,'a') +
        "\n[FileNames]\nRules=" + std::string(59,'r') + ".ini\nExpand=" + std::string(55,'x') + "%02d.mix");
    out = Run(path);
    Check(out.names.window_title[254] == L'a' && out.names.files[YR_NAME_RULES][62] == 'i' &&
        out.names.files[YR_NAME_EXPAND][62] == 'x', "maximum valid lengths");
    for (const auto* bad : {"[General]\nFileSuffix=1234567890abcdefz", "[General]\nFileSuffix=../",
         "[General]\nFallbackToMD=perhaps", "[FileNames]\nRules=..\\rules.ini", "[FileNames]\nRules=aux.ini",
         "[FileNames]\nExpand=Patch%s.mix", "[FileNames]\nExpand=Patch%02d%02d.mix",
         "[FileNames]\nMaps=%02d.mix", "[FileNames]\nMovies=Video01.mix",
         "[FileNames]\nSettings=Spawn.ini", "[FileNames]\nKeyboard=Rename.ini", "[FileNames]\nArt=bad.exe",
         "[General]\nWindowTitle=\xff", "[General]\nWindowTitle=\"unclosed", "[Unknown]\nFileSuffix=wod",
         "[General]\nWindowTitle=Good\nFileSufix=misspelled", "[FileNames]\nUnknown=test.ini"}) {
        Write(bad);
        Run(path, true);
    }
    Write(std::string(65537, ' '));
    Run(path,true);
    Write("[FileNames]\nRules=" + std::string(60,'r') + ".ini");
    Run(path,true);
    Write(std::string("[General]\nWindowTitle=a") + '\0' + "b");
    Run(path,true);
    Write("[General]\nWindowTitle=" + std::string(256,'a'));
    Run(path,true);
    Write("[General]\nWindowTitle=\n");
    out = Run(path);
    Check(!out.names.window_title[0] && !out.names.suffix[0], "blank defaults after reload");
    fs::remove("Rename.ini");
    fs::current_path(old);
    Check(fs::remove(root), "clean temporary directory");
    std::puts("PASS discovery contract, INI, Unicode, errors, service boundaries and unload");
    return 0;
}

// SPDX-License-Identifier: GPL-3.0-or-later
#include "config.h"
#include <cstdio>
#include <memory>

namespace {
int32_t __cdecl Start(const YR_ExtensionHostV1* host, void** state) noexcept {
    if (!state || !host || host->struct_size < sizeof(*host) ||
        host->abi_version != YR_EXTENSION_ABI_V1) return 1;
    *state = nullptr;
    try {
        auto names = std::make_unique<YR_BootstrapNamesV1>();
        unsigned line{};
        switch (Rename::Read(*names, line)) {
        case Rename::Result::Missing: return 0;
        case Rename::Result::Loaded: *state = names.release(); return 0;
        default:
            if (host->log) {
                char text[128];
                std::snprintf(text, sizeof(text), "Rename.ini: invalid configuration at line %u (0 = file or encoding)", line);
                host->log(host->log_context, text);
            }
            return 1;
        }
    } catch (...) { return 1; }
}
void __cdecl Stop(void* state) noexcept {
    delete static_cast<YR_BootstrapNamesV1*>(state);
}
int32_t __cdecl Publish(void* state, const YR_ServicesV1* services) noexcept {
    if (!state) return 0;
    if (!services || services->struct_size < sizeof(*services) ||
        services->abi_version != YR_SERVICES_ABI_V1 || !services->publish) return 1;
    return services->publish(services->context, YR_BOOTSTRAP_NAMES_SERVICE,
        YR_BOOTSTRAP_NAMES_ABI, state, sizeof(YR_BootstrapNamesV1));
}
constexpr YR_ExtensionApiV1 api{sizeof(api), YR_EXTENSION_ABI_V1, Start, Stop, nullptr};
constexpr YR_ServiceHooksV1 hooks{sizeof(hooks), YR_SERVICES_ABI_V1, Publish, nullptr, nullptr};
}
extern "C" __declspec(dllexport) const YR_ExtensionApiV1* __cdecl
YR_Extension_Bootstrap(uint32_t version) noexcept {
    return version == api.abi_version ? &api : nullptr;
}
extern "C" __declspec(dllexport) const YR_ServiceHooksV1* __cdecl
YR_Extension_Services(uint32_t version) noexcept {
    return version == hooks.abi_version ? &hooks : nullptr;
}

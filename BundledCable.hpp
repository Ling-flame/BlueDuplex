#pragma once
#include "BundledSetup.hpp"

namespace bundled_cable {
inline HRSRC resource() {
    return FindResourceW(nullptr, MAKEINTRESOURCEW(401), RT_RCDATA);
}

inline std::filesystem::path unpack(const bundled::SetupDirectory& dir) {
    bundled::write(dir.path / L"VB-CABLE.zip", bundled::bytes(resource()));

    wchar_t system[MAX_PATH]{};
    auto len = GetSystemDirectoryW(system, ARRAYSIZE(system));
    winrt::check_bool(len && len < ARRAYSIZE(system));
    auto tar = std::filesystem::path(system) / L"tar.exe";
    std::wstring args = L"tar.exe -xf VB-CABLE.zip";
    STARTUPINFOW si{sizeof(si)};
    PROCESS_INFORMATION pi{};
    winrt::check_bool(CreateProcessW(tar.c_str(), args.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
        nullptr, dir.path.c_str(), &si, &pi));
    wil::unique_handle process(pi.hProcess), thread(pi.hThread);
    winrt::check_bool(WaitForSingleObject(process.get(), INFINITE) == WAIT_OBJECT_0);
    DWORD code = 0;
    winrt::check_bool(GetExitCodeProcess(process.get(), &code));
    if (code) throw winrt::hresult_error(HRESULT_FROM_WIN32(ERROR_INVALID_DATA));
    return dir.path / L"VBCABLE_Setup_x64.exe";
}

inline void install() {
    bundled::SetupDirectory dir;
    auto setup = unpack(dir);
    bundled::runElevated(setup, nullptr, dir.path.c_str(), SW_SHOWNORMAL);
}
}

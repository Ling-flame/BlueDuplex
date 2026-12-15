#pragma once
#include <filesystem>
#include <fstream>
#include <span>
#include <shellapi.h>
#include <wil/resource.h>
#include <winrt/base.h>

namespace bundled {
struct SetupDirectory {
    std::filesystem::path path;
    SetupDirectory() {
        GUID guid{};
        winrt::check_hresult(CoCreateGuid(&guid));
        wchar_t name[40]{};
        StringFromGUID2(guid, name, ARRAYSIZE(name));
        path = std::filesystem::temp_directory_path() / (std::wstring(L"BlueDuplex-") + name);
        if (!std::filesystem::create_directory(path))
            throw winrt::hresult_error(HRESULT_FROM_WIN32(ERROR_ALREADY_EXISTS));
    }
    SetupDirectory(const SetupDirectory&) = delete;
    ~SetupDirectory() {
        std::error_code ignored;
        std::filesystem::remove_all(path, ignored);
    }
};

inline std::span<const BYTE> bytes(HRSRC res) {
    winrt::check_bool(res != nullptr);
    auto size = SizeofResource(nullptr, res);
    auto data = LockResource(LoadResource(nullptr, res));
    winrt::check_bool(data && size);
    return {static_cast<const BYTE*>(data), size};
}

inline void write(std::filesystem::path const& path, std::span<const BYTE> payload) {
    std::ofstream file(path, std::ios::binary);
    file.exceptions(std::ios::badbit | std::ios::failbit);
    file.write(reinterpret_cast<const char*>(payload.data()), payload.size());
    file.close();
}

inline DWORD runElevated(std::filesystem::path const& exe, const wchar_t* args, const wchar_t* dir, int show) {
    SHELLEXECUTEINFOW info{sizeof(info)};
    info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    info.lpVerb = L"runas";
    info.lpFile = exe.c_str();
    info.lpParameters = args;
    info.lpDirectory = dir;
    info.nShow = show;
    winrt::check_bool(ShellExecuteExW(&info));
    wil::unique_handle process(info.hProcess);
    winrt::check_bool(WaitForSingleObject(process.get(), INFINITE) == WAIT_OBJECT_0);
    DWORD result;
    winrt::check_bool(GetExitCodeProcess(process.get(), &result));
    return result;
}
}

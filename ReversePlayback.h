#pragma once
#include <windows.h>

// Completion is posted to the owning window with an HRESULT in lParam.
constexpr UINT WM_REVERSE_DONE = WM_APP + 4;
#include <string>
#include <vector>
constexpr UINT WM_REVERSE_FORMAT = WM_APP + 5;
constexpr UINT WM_REVERSE_ROUTE = WM_APP + 6;
enum class ReverseOutput { none, steam, cable };
constexpr HRESULT NoPhoneOutput = HRESULT_FROM_WIN32(ERROR_DEVICE_NOT_AVAILABLE);
struct ReversePeer {
    unsigned long long address;
    std::wstring name, displayAddress;
    bool phoneLike;
};
bool HasReverseVirtualOutput();
std::vector<ReversePeer> PairedReceivers();
bool StartReversePlayback(HWND owner, unsigned long long phone);
void StopReversePlayback();
void JoinReversePlayback();

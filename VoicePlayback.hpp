#pragma once
#include <appmodel.h>
#include <winrt/Windows.ApplicationModel.Calls.h>

using winrt::Windows::ApplicationModel::Calls::PhoneLineTransport;
using winrt::Windows::ApplicationModel::Calls::PhoneLineTransportDevice;
using winrt::Windows::ApplicationModel::Calls::TransportDeviceAudioRoutingStatus;

static std::vector<DeviceInformation> voicePhones;
static PhoneLineTransportDevice voiceDevice{nullptr};
static PhoneLineTransportDevice::AudioRoutingStatusChanged_revoker voiceChanged;
static winrt::hstring voiceId;
static bool voiceConnecting;
static unsigned voiceGeneration;

static bool HasPackageIdentity() {
    UINT32 length = 0;
    return GetCurrentPackageFullName(&length, nullptr) == ERROR_INSUFFICIENT_BUFFER;
}

static void StopVoice() {
    ++voiceGeneration;
    voiceChanged.revoke();
    if (voiceDevice) {
        try {
            if (voiceDevice.IsRegistered()) voiceDevice.UnregisterApp();
        } CATCH_LOG();
        voiceDevice = nullptr;
    }
    voiceId.clear();
    voiceConnecting = false;
}

// Windows owns the SCO stream and uses the PC's communications devices.
// Keep the registration alive even when the tray panel is dismissed.
static winrt::fire_and_forget ToggleVoice(winrt::hstring id) {
    panelError.clear();
    bool disconnect = voiceId == id;
    StopVoice();
    if (disconnect) {
        RefreshPanel();
        co_return;
    }

    const auto generation = voiceGeneration;
    voiceId = id;
    voiceConnecting = true;
    RefreshPanel();
    std::wstring error;
    try {
        auto device = PhoneLineTransportDevice::FromId(id);
        if (!device) winrt::throw_hresult(HRESULT_FROM_WIN32(ERROR_DEVICE_NOT_CONNECTED));
        auto access = co_await device.RequestAccessAsync();
        if (!(co_await WindowThread{}) || generation != voiceGeneration) co_return;
        if (access != DeviceAccessStatus::Allowed) winrt::throw_hresult(E_ACCESSDENIED);
        if (!device.IsRegistered()) device.RegisterApp();
        voiceDevice = device;
        // A phone may accept the registration but defer the audio link until a call.
        try {
            if (device.try_as<winrt::Windows::ApplicationModel::Calls::IPhoneLineTransportDevice2>()) {
                voiceChanged = device.AudioRoutingStatusChanged(winrt::auto_revoke, [](auto const&, auto const&) {
                    PostToWindow([] { RefreshPanel(); });
                });
            }
        } CATCH_LOG();
        try { co_await device.ConnectAsync(); } CATCH_LOG();
        if (!device.IsRegistered())
            error = UI(L"请在手机蓝牙设置里开启这台电脑的「通话」，再点连接。", L"Enable calls for this PC in your phone’s Bluetooth settings and retry.");
    } catch (winrt::hresult_error const& e) {
        error = e.code() == E_ACCESSDENIED ?
            UI(L"Windows 拒绝通话权限。请使用安装版，并在系统提示时允许访问。", L"Windows denied call access. Use the installed version and allow access when prompted.") :
            e.message().c_str();
    }
    if (!(co_await WindowThread{}) || generation != voiceGeneration) co_return;
    voiceConnecting = false;
    if (!error.empty()) {
        StopVoice();
        panelError = std::move(error);
    }
    RefreshPanel();
}

static const wchar_t* VoiceStatus() {
    if (voiceConnecting) return _(L"Connecting");
    try {
        if (voiceDevice.try_as<winrt::Windows::ApplicationModel::Calls::IPhoneLineTransportDevice2>() &&
            voiceDevice.AudioRoutingStatus() == TransportDeviceAudioRoutingStatus::CannotRouteToLocalDevice)
            return UI(L"等待手机选择蓝牙通话", L"Waiting for phone call audio");
    } CATCH_LOG();
    return UI(L"已启用 · 手机通话时选择蓝牙", L"Enabled · Select Bluetooth in the call");
}

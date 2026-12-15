#pragma once
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.h>
#include <dwmapi.h>
#include "BundledCable.hpp"
#pragma comment(lib, "dwmapi")

static HWND panelWindow, panelChild;
static DesktopWindowXamlSource panelSource{nullptr};
static StackPanel panelRows{nullptr};
static TextBlock panelTitle{nullptr}, panelSubtitle{nullptr}, panelMessage{nullptr};
static Button panelSwitch{nullptr};
static Flyout receiverFlyout{nullptr};
static StackPanel receiverRows{nullptr};
static TextBlock receiverMessage{nullptr};
static void RefreshPanel();
static bool sendingPage, showOtherReceivers;
static unsigned panelGeneration;
static bool offerCableSetup, cableSetupBusy;
static std::wstring panelError;
static std::vector<DeviceInformation> sources;
static std::vector<ReversePeer> receivers;

static const wchar_t* UI(const wchar_t* zh, const wchar_t* en) {
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_CHINESE ? zh : en;
}

#include "VoicePlayback.hpp"

#ifdef BLUEDUPLEX_VOICE_SETUP
#include "VoiceSetup.hpp"
static bool voiceSetupBusy, voiceInstalled, voiceTrusted;
static winrt::hstring voiceLaunch;

static bool ReadyToSwitch() {
    if (!reverseActive && !cableSetupBusy && g_audioPlaybackConnections.empty()) return true;
    MessageBoxW(g_hWnd, UI(L"请先断开媒体连接并结束其他安装，再切换到语音版。",
        L"Stop playback transfers and finish other setup before switching to Voice."),
        L"BlueDuplex", MB_OK | MB_ICONINFORMATION);
    return false;
}

static winrt::fire_and_forget InstallVoice() {
    if (voiceSetupBusy || !ReadyToSwitch()) co_return;
    voiceSetupBusy = true;
    RefreshPanel();
    co_await winrt::resume_background();
    winrt::hstring app;
    HRESULT result = S_OK;
    try { app = voice_setup::install(); }
    catch (...) { result = winrt::to_hresult(); }
    if (!(co_await WindowThread{})) co_return;
    voiceSetupBusy = false;
    if (SUCCEEDED(result) && ReadyToSwitch()) {
        voiceLaunch = app;
        PostMessageW(g_hWnd, WM_CLOSE, 0, 0);
    } else if (FAILED(result) && result != HRESULT_FROM_WIN32(ERROR_CANCELLED)) {
        wchar_t message[600];
        swprintf_s(message, UI(L"未能安装语音版（0x%08X）。媒体播放仍可使用。\n%.420s",
            L"Voice setup failed (0x%08X). Media playback is still available.\n%.420s"),
            static_cast<unsigned>(result), winrt::hresult_error(result).message().c_str());
        MessageBoxW(g_hWnd, message, L"BlueDuplex", MB_OK | MB_ICONWARNING);
    }
    RefreshPanel();
}
#endif

static auto Brush(unsigned rgb) {
    return winrt::Windows::UI::Xaml::Media::SolidColorBrush(
        winrt::Windows::UI::Color{255, BYTE(rgb >> 16), BYTE(rgb >> 8), BYTE(rgb)});
}

static TextBlock PanelText(winrt::hstring const& value, double size, unsigned color) {
    TextBlock text;
    text.Text(value);
    text.FontSize(size);
    text.Foreground(Brush(color));
    text.TextTrimming(TextTrimming::CharacterEllipsis);
    return text;
}

static winrt::fire_and_forget InstallCable() {
    if (cableSetupBusy) co_return;
    cableSetupBusy = true;
    RefreshPanel();
    co_await winrt::resume_background();
    HRESULT result = S_OK;
    bool available = false;
    try {
        bundled_cable::install();
        available = HasReverseVirtualOutput();
    } catch (...) { result = winrt::to_hresult(); }
    if (!(co_await WindowThread{})) co_return;
    cableSetupBusy = false;
    if (SUCCEEDED(result)) {
        offerCableSetup = !available;
        panelError = available ? UI(L"虚拟输出已就绪。",L"Virtual output is ready.") :
            UI(L"安装程序已关闭。完成安装后请按提示重启电脑。",L"Setup closed. Restart Windows if the installer requested it.");
    } else if (result != HRESULT_FROM_WIN32(ERROR_CANCELLED)) {
        panelError = winrt::hresult_error(result).message().c_str();
    }
    RefreshPanel();
}

static bool ReceivingAudio() {
    for (const auto& [id, s] : g_audioPlaybackConnections)
        if (s->wasOpened && !s->opening) return true;
    return false;
}

static void AddDeviceRow(StackPanel const& rows, bool reverse, winrt::hstring const& name, winrt::hstring const& detail,
                         const wchar_t* action, bool active, std::function<void()> click) {
    Grid line;
    for (int i = 0; i < 3; ++i) {
        ColumnDefinition col;
        col.Width(i == 1 ? GridLength{1, GridUnitType::Star} : GridLength{1, GridUnitType::Auto});
        line.ColumnDefinitions().Append(col);
    }
    FontIcon icon;
    icon.Glyph(reverse ? L"\xE8EA" : L"\xE702");
    icon.FontSize(23);
    icon.Foreground(Brush(active ? 0x48dfb4 : 0x6bcdf6));
    Border tile;
    tile.Width(46); tile.Height(46); tile.CornerRadius({10,10,10,10});
    tile.Background(Brush(0x34424f)); tile.Child(icon);
    line.Children().Append(tile);
    StackPanel info;
    info.Margin({14,0,10,0}); info.VerticalAlignment(VerticalAlignment::Center);
    info.Children().Append(PanelText(name, 18, 0xf5f7fb));
    info.Children().Append(PanelText(detail, 12, active ? 0x56deba : 0xa3b4c9));
    Grid::SetColumn(info, 1); line.Children().Append(info);
    Button btn;
    btn.Content(winrt::box_value(action));
    btn.CornerRadius({6,6,6,6}); btn.MinWidth(70); btn.VerticalAlignment(VerticalAlignment::Center);
    btn.Click([click](auto const&, auto const&) { click(); });
    Grid::SetColumn(btn, 2); line.Children().Append(btn);
    Border card;
    card.CornerRadius({10,10,10,10}); card.Padding({14,12,14,12});
    card.Background(Brush(active ? 0x233a39 : 0x2b3038));
    card.BorderThickness({1,1,1,1}); card.BorderBrush(Brush(active ? 0x347e70 : 0x39414d));
    card.Child(line); rows.Children().Append(card);
}

static void FillPanel(bool reverse, StackPanel const& rows, TextBlock const& message) {
    rows.Children().Clear();
    if (reverse) {
        static const wchar_t* formats[] = {L"",L"APC1 · PCM μ-law",L"ADPCM · 196 kb/s",L"ADPCM · 49 kb/s",L"MP3 · 48 kb/s",L"MP3 · 40 kb/s",L"Opus · 48 kb/s",L"Opus · 40 kb/s"};
        if (!reverseActive && (offerCableSetup || cableSetupBusy)) {
            if (!bundled_cable::resource()) {
                message.Text(UI(L"请先安装 VB-CABLE 或启用 Steam Streaming Speakers。", L"Install VB-CABLE or enable Steam Streaming Speakers first."));
                return;
            }
            Button setup;
            setup.Content(winrt::box_value(UI(L"安装内置虚拟声卡 · VB-CABLE",L"Install bundled VB-CABLE")));
            setup.IsEnabled(!cableSetupBusy);
            setup.Click([](auto const&, auto const&) { InstallCable(); });
            rows.Children().Append(setup);
            message.Text(panelError.empty() ?
                UI(L"仅在手机播放需要虚拟声卡。请安装并按提示重启电脑。", L"Phone-only playback needs a virtual output. Install it and restart Windows as directed.") : panelError.c_str());
            return;
        }
        bool others = false;
        for (const auto& peer : receivers) {
            if (!peer.phoneLike && peer.address != reversePeer) {
                others = true;
                if (!showOtherReceivers) continue;
            }
            bool current = reverseActive && reversePeer == peer.address;
            std::wstring detail = peer.displayAddress;
            if (current) detail += std::wstring(L"   ·   ") + (reverseFormat < ARRAYSIZE(formats) && reverseFormat ? formats[reverseFormat] : _(L"Connecting"));
            AddDeviceRow(rows,true,winrt::hstring(peer.name), winrt::hstring(detail), current ? UI(L"停止",L"Stop") : reverseActive ? UI(L"切换",L"Switch") : UI(L"发送",L"Send"), current, [peer, current] {
                if (current) { nextReceiver = 0; StopReversePlayback(); return; }
                if (reverseActive) {
                    nextReceiver = peer.address;
                    panelError = UI(L"正在切换接收设备…",L"Switching receiver…");
                    StopReversePlayback();
                } else {
                    panelError.clear();
                    reverseActive = StartReversePlayback(g_hWnd, peer.address);
                    reversePeer = reverseActive ? peer.address : 0;
                }
                RefreshPanel();
            });
        }
        if (others) {
            Button more;
            more.Content(winrt::box_value(showOtherReceivers ? UI(L"收起其他设备",L"Hide other devices") : UI(L"其他已配对设备",L"Other paired devices")));
            more.Click([](auto const&,auto const&) { showOtherReceivers = !showOtherReceivers; RefreshPanel(); });
            rows.Children().Append(more);
        }
    } else {
        if (HasPackageIdentity()) {
            rows.Children().Append(PanelText(UI(L"语音通话", L"Voice calls"), 14, 0x91adc8));
            if (voicePhones.empty())
                rows.Children().Append(PanelText(UI(L"未找到支持蓝牙通话的手机", L"No phones with Bluetooth calling found"), 13, 0xb1c1d4));
            for (auto const& phone : voicePhones) {
                auto id = phone.Id();
                bool selected = voiceId == id;
                AddDeviceRow(rows, false, phone.Name(), selected ? VoiceStatus() :
                    UI(L"使用电脑耳机和麦克风", L"Use the PC’s headset and microphone"),
                    selected ? (voiceConnecting ? UI(L"取消",L"Cancel") : UI(L"断开",L"Disconnect")) :
                        UI(L"连接",L"Connect"), selected, [id] { ToggleVoice(id); });
            }
        }
#ifdef BLUEDUPLEX_VOICE_SETUP
        else {
            auto detail = voiceInstalled ? UI(L"已安装 · 切换到语音版",L"Voice is installed") :
                voiceTrusted ? UI(L"证书已受信任 · 安装或更新语音版",L"Trusted signer · Install or update Voice") :
                    UI(L"首次启用会在本机信任 BlueDuplex 证书",L"Trust the BlueDuplex certificate on this PC");
            auto action = voiceSetupBusy ? UI(L"请稍候…",L"Working…") :
                voiceInstalled ? UI(L"打开",L"Open") : voiceTrusted ? UI(L"安装",L"Install") : UI(L"信任并安装",L"Trust & install");
            AddDeviceRow(rows, false, UI(L"语音通话",L"Voice calls"), detail, action, voiceInstalled, [] { InstallVoice(); });
        }
#endif
        rows.Children().Append(PanelText(UI(L"媒体播放", L"Media playback"), 14, 0x91adc8));
        for (auto const& device : sources) {
            std::wstring id(device.Id());
            auto it = g_audioPlaybackConnections.find(id);
            bool has = it != g_audioPlaybackConnections.end();
            auto detail = has ? (it->second->opening ? _(L"Connecting") : UI(L"已连接 · 接收手机媒体声音",L"Connected · A2DP reception"))
                              : UI(L"音乐、视频和游戏声音",L"Paired · Receive phone audio");
            AddDeviceRow(rows,false,device.Name(), detail, has ? UI(L"断开",L"Disconnect") : UI(L"连接",L"Connect"), has, [device,id] {
                panelError.clear();
                auto entry = g_audioPlaybackConnections.extract(id);
                if (entry) {
                    entry.mapped()->RestoreCapture(id);
                    if (entry.mapped()->connection) entry.mapped()->connection.Close();
                } else SelectDevice(device);
                RefreshPanel();
            });
        }
    }
    const wchar_t* hint = UI(L"语音时在手机应用里选择蓝牙，媒体播放时在手机上选择这台电脑。", L"Select Bluetooth in a call, or this PC as your phone’s media output.");
    if (!HasPackageIdentity()) {
#ifdef BLUEDUPLEX_VOICE_SETUP
        hint = voiceInstalled ? UI(L"以后可以直接从开始菜单打开 BlueDuplex。",L"Next time, open BlueDuplex directly from Start.") :
            UI(L"只在信任此来源时安装。首次导入证书需要管理员确认，安装后将自动打开语音版。",
               L"Only install from a source you trust. First-time certificate setup needs admin approval.");
#else
        hint = UI(L"语音通话需要 Windows 安装版。请从项目发布页下载 Windows 压缩包。", L"For calls, get the Windows ZIP from the releases page.");
#endif
    }
    if (reverse) {
        hint = UI(L"请先在手机 BlueDuplex 中点「开始接收」。", L"Tap Listen in BlueDuplex on your phone first.");
        if (reverseActive && reverseFormat)
            hint = reverseOutput == ReverseOutput::cable ?
                UI(L"声音通过 CABLE Input 发往手机。",L"Sending through CABLE Input.") :
                UI(L"声音通过 Steam Streaming Speakers 发往手机。",L"Sending through Steam Streaming Speakers.");
    }
    message.Text(!panelError.empty() && reverse == sendingPage ? panelError.c_str() : hint);
}

static void RefreshPanel() {
    if (g_nid.hWnd) UpdateNotifyIcon();
    if (!panelRows || !IsWindowVisible(panelWindow)) return;
    FillPanel(false,panelRows,panelMessage);
    if (sendingPage) FillPanel(true,receiverRows,receiverMessage);
}

static winrt::fire_and_forget LoadPanelDevices() {
    unsigned generation = ++panelGeneration;
    bool reverse = sendingPage;
    panelError = UI(L"正在读取已配对设备…",L"Loading paired devices…");
    RefreshPanel();
    try {
        if (reverse) {
            co_await winrt::resume_background();
            bool needsSetup = !HasReverseVirtualOutput();
            auto list = PairedReceivers();
            if (!(co_await WindowThread{}) || generation != panelGeneration) co_return;
            offerCableSetup = needsSetup;
            receivers = std::move(list);
        } else {
            auto list = co_await DeviceInformation::FindAllAsync(AudioPlaybackConnection::GetDeviceSelector());
            if (!(co_await WindowThread{}) || generation != panelGeneration) co_return;
            sources.clear();
            for (auto const& device : list) sources.push_back(device);
            if (HasPackageIdentity()) {
                auto phones = co_await DeviceInformation::FindAllAsync(
                    PhoneLineTransportDevice::GetDeviceSelector(PhoneLineTransport::Bluetooth));
                if (!(co_await WindowThread{}) || generation != panelGeneration) co_return;
                voicePhones.assign(phones.begin(), phones.end());
                if (!voiceId.empty() && std::none_of(voicePhones.begin(), voicePhones.end(),
                    [](auto const& phone) { return phone.Id() == voiceId; })) StopVoice();
            }
#ifdef BLUEDUPLEX_VOICE_SETUP
            else {
                co_await winrt::resume_background();
                bool installed = false, trusted = false;
                try {
                    installed = !voice_setup::installedApp().empty();
                    trusted = voice_setup::machineTrust(false);
                } CATCH_LOG();
                if (!(co_await WindowThread{}) || generation != panelGeneration) co_return;
                voiceInstalled = installed;
                voiceTrusted = trusted;
            }
#endif
        }
        panelError.clear();
    } catch (...) {
        auto hr = E_FAIL;
        try { throw; } catch (winrt::hresult_error const& e) { hr = e.code(); } catch (...) {}
        PostToWindow([generation,hr] {
            if (generation == panelGeneration) {
                panelError = UI(L"读取设备失败 · ",L"Could not list devices · ");
                panelError += winrt::hresult_error(hr).message().c_str();
                RefreshPanel();
            }
        });
        co_return;
    }
    RefreshPanel();
}

// A non-activating window (e.g. the taskbar) can receive a click without
// sending WM_ACTIVATEAPP. Observe only button-down while the panel is open.
static HHOOK panelClickObserver;
static LRESULT CALLBACK OutsideButton(int code, WPARAM kind, LPARAM info) {
    if (code == HC_ACTION && (kind == WM_LBUTTONDOWN || kind == WM_RBUTTONDOWN ||
            kind == WM_MBUTTONDOWN || kind == WM_XBUTTONDOWN)) {
        DWORD process = 0;
        auto point = reinterpret_cast<const MSLLHOOKSTRUCT*>(info)->pt;
        GetWindowThreadProcessId(WindowFromPoint(point), &process);
        // Keep the secondary XAML flyout interactive. It owns another HWND.
        if (process != GetCurrentProcessId()) PostMessageW(panelWindow, WM_CLOSE, 0, 0);
    }
    return CallNextHookEx(nullptr, code, kind, info);
}

static void DismissPanel(HWND hwnd) {
    if (panelClickObserver) UnhookWindowsHookEx(std::exchange(panelClickObserver, nullptr));
    if (!IsWindowVisible(hwnd)) return;
    ShowWindow(hwnd, SW_HIDE);
    if (sendingPage && receiverFlyout) receiverFlyout.Hide();
}

static LRESULT CALLBACK PanelProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    if (msg == WM_CLOSE || (msg == WM_KEYDOWN && w == VK_ESCAPE) || (msg == WM_ACTIVATEAPP && !w)) {
        DismissPanel(hwnd);
        return 0;
    }
    if (msg == WM_SIZE && panelChild) MoveWindow(panelChild,0,0,LOWORD(l),HIWORD(l),TRUE);
    if (msg == WM_DPICHANGED) {
        auto r = reinterpret_cast<RECT*>(l);
        SetWindowPos(hwnd,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER);
        return 0;
    }
    return DefWindowProcW(hwnd,msg,w,l);
}

static void ShowConnectionPanel() {
    try {
        if (!panelWindow) {
            WNDCLASSW cls{};
            cls.lpfnWndProc = PanelProc; cls.hInstance = g_hInst;
            cls.hCursor = LoadCursorW(nullptr, IDC_ARROW); cls.lpszClassName = L"BlueDuplexPanel";
            cls.hIcon = LoadIconW(g_hInst,MAKEINTRESOURCEW(IDI_AUDIOPLAYBACKCONNECTOR));
            RegisterClassW(&cls);
            panelWindow = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST,cls.lpszClassName,L"BlueDuplex",WS_POPUP | WS_BORDER,0,0,1,1,nullptr,nullptr,g_hInst,nullptr);
            winrt::check_bool(panelWindow != nullptr);
            int rounded = 2;
            DwmSetWindowAttribute(panelWindow,33,&rounded,sizeof(rounded));
            panelSource = DesktopWindowXamlSource();
            auto native = panelSource.as<IDesktopWindowXamlSourceNative2>();
            winrt::check_hresult(native->AttachToWindow(panelWindow));
            winrt::check_hresult(native->get_WindowHandle(&panelChild));
            using winrt::Windows::UI::Xaml::Markup::XamlReader;
            auto root = XamlReader::Load(LR"(<Grid xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml" RequestedTheme="Dark" Background="#1E222A" Padding="22">
<Grid.RowDefinitions><RowDefinition Height="Auto"/><RowDefinition Height="*"/><RowDefinition Height="Auto"/></Grid.RowDefinitions>
<Grid><StackPanel><TextBlock Text="BlueDuplex" Foreground="#91ADC8" FontSize="12"/><TextBlock x:Name="Title" FontSize="26"/><TextBlock x:Name="Subtitle" Foreground="#B1C1D4" Margin="0,4,0,14"/></StackPanel>
<Button x:Name="Switch" HorizontalAlignment="Right" VerticalAlignment="Top" Margin="0,6,0,0" Background="#65C8F3" Foreground="#102238" CornerRadius="8" Padding="16,9"/></Grid>
<ScrollViewer Grid.Row="1" VerticalScrollBarVisibility="Auto"><StackPanel Spacing="12"><StackPanel x:Name="Rows" Spacing="10"/><Border Background="#252A33" Padding="16" CornerRadius="10"><TextBlock x:Name="Message" Foreground="#B3C4D8" TextWrapping="Wrap"/></Border></StackPanel></ScrollViewer>
<Grid Grid.Row="2" Margin="0,12,0,0" BorderThickness="0,1,0,0" BorderBrush="#39404A" Padding="0,12,0,0"><Button x:Name="Settings" HorizontalAlignment="Left" Background="Transparent" Foreground="#74D0FA"/></Grid></Grid>)").as<Grid>();
            panelRows = root.FindName(L"Rows").as<StackPanel>();
            panelTitle = root.FindName(L"Title").as<TextBlock>();
            panelSubtitle = root.FindName(L"Subtitle").as<TextBlock>();
            panelMessage = root.FindName(L"Message").as<TextBlock>();
            panelSwitch = root.FindName(L"Switch").as<Button>();
            panelTitle.Text(UI(L"连接", L"Connect"));
            panelSubtitle.Text(UI(L"手机声音 → 电脑",L"Phone audio → PC"));
            panelSwitch.Content(winrt::box_value(UI(L"连接安卓  ›",L"Connect Android  ›")));
            auto secondary = XamlReader::Load(LR"(<Grid xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml" RequestedTheme="Dark" Background="#222932" CornerRadius="10" Padding="14" Width="330" MaxHeight="360">
<Grid.RowDefinitions><RowDefinition Height="Auto"/><RowDefinition Height="*"/></Grid.RowDefinitions>
<StackPanel><TextBlock x:Name="SendTitle" FontSize="19"/><TextBlock x:Name="SendDescription" Foreground="#8AB9D4" Margin="0,3,0,12"/></StackPanel>
<ScrollViewer Grid.Row="1" VerticalScrollBarVisibility="Auto"><StackPanel Spacing="10"><StackPanel x:Name="Devices" Spacing="8"/><TextBlock x:Name="Hint" Foreground="#ACBBD0" TextWrapping="Wrap"/></StackPanel></ScrollViewer></Grid>)").as<Grid>();
            secondary.FindName(L"SendTitle").as<TextBlock>().Text(UI(L"电脑声音 → 安卓手机", L"Send PC audio to Android"));
            secondary.FindName(L"SendDescription").as<TextBlock>().Text(UI(L"仅在手机播放", L"Phone only"));
            receiverRows = secondary.FindName(L"Devices").as<StackPanel>();
            receiverMessage = secondary.FindName(L"Hint").as<TextBlock>();
            receiverFlyout = Flyout();
            receiverFlyout.Content(secondary);
            receiverFlyout.ShouldConstrainToRootBounds(false);
            receiverFlyout.Placement(winrt::Windows::UI::Xaml::Controls::Primitives::FlyoutPlacementMode::RightEdgeAlignedTop);
            receiverFlyout.Closed([](auto const&, auto const&) {
                sendingPage = false;
                if (IsWindowVisible(panelWindow)) LoadPanelDevices();
            });
            panelSwitch.Click([](auto const&,auto const&) {
                sendingPage = true;
                LoadPanelDevices();
                receiverFlyout.ShowAt(panelSwitch);
            });
            auto settings = root.FindName(L"Settings").as<Button>();
            settings.Content(winrt::box_value(_(L"Bluetooth Settings")));
            settings.Click([](auto const&,auto const&) {winrt::Windows::System::Launcher::LaunchUriAsync(Uri(L"ms-settings:bluetooth"));});
            panelSource.Content(root);
        }
        POINT p; GetCursorPos(&p);
        MONITORINFO monitor{sizeof(monitor)};
        GetMonitorInfoW(MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST),&monitor);
        auto r = monitor.rcWork;
        SetWindowPos(panelWindow,HWND_TOPMOST,p.x,p.y,0,0,SWP_NOSIZE | SWP_NOACTIVATE);
        int dpi = GetDpiForWindow(panelWindow);
        int width = (std::min)(LONG(MulDiv(500,dpi,96)),r.right-r.left);
        int height = (std::min)(LONG(MulDiv(460,dpi,96)),r.bottom-r.top);
        SetWindowPos(panelWindow,HWND_TOPMOST,std::clamp<LONG>(p.x-width+24,r.left,r.right-width),std::clamp<LONG>(p.y-height-8,r.top,r.bottom-height),width,height,SWP_SHOWWINDOW);
        ShowWindow(panelChild,SW_SHOW); SetForegroundWindow(panelWindow);
        if (!panelClickObserver) {
            panelClickObserver = SetWindowsHookExW(WH_MOUSE_LL, OutsideButton, g_hInst, 0);
            LOG_LAST_ERROR_IF(!panelClickObserver);
        }
        sendingPage = false; showOtherReceivers = false;
        LoadPanelDevices();
    } catch (...) {
        LOG_CAUGHT_EXCEPTION();
        MessageBoxW(g_hWnd,winrt::hresult_error(winrt::to_hresult()).message().c_str(),L"BlueDuplex",MB_OK|MB_ICONWARNING);
    }
}

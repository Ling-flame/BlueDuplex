<img src="AudioPlaybackConnector.svg" width="68" height="68" alt="BlueDuplex">

# BlueDuplex

用电脑耳机听手机里的队友语音，或把电脑声音送到安卓手机。两台设备通过蓝牙传输声音，无需连接同一个 Wi-Fi。语音软件本身仍需联网。

[下载最新版](https://github.com/Ling-flame/BlueDuplex/releases/latest) · [English](README.en.md)

## 下载与首次使用

- **电脑端**下载 [BlueDuplex-Windows-x64.zip](https://github.com/Ling-flame/BlueDuplex/releases/latest/download/BlueDuplex-Windows-x64.zip)，解压后运行 `BlueDuplex.exe`。一个包就能使用全部功能。电脑需支持蓝牙，系统为 Windows 10 2004 或更高版本（x64）。
- **手机端**只有在用安卓手机听电脑声音时才需要安装 [BlueDuplex.apk](https://github.com/Ling-flame/BlueDuplex/releases/latest/download/BlueDuplex.apk)，支持 Android 8 及以上。已安装安卓 2.0.0 的用户可继续使用。用手机语音或向电脑播放音乐时，手机无需安装 BlueDuplex。

在 Windows **设置 → 蓝牙和设备 → 添加设备** 中选择手机，确认两端配对码一致。左键点击任务栏右侧的 BlueDuplex 图标打开面板，点击面板外即可收起。图标可能藏在向上的小箭头里。右键可打开蓝牙设置或退出。

### 首次启用语音通话

1. 先断开 BlueDuplex 中正在播放的媒体连接。打开电脑托盘面板，找到 **语音通话**。
2. 确认程序来自[本项目发布页](https://github.com/Ling-flame/BlueDuplex/releases/latest)，点击 **信任并安装**。Windows 可能显示「未知发布者」。只在确认来源可信时同意管理员授权，取消后仍能使用媒体功能。
3. 程序会自动导入证书、安装并打开语音版。以后直接从 Windows 开始菜单打开 **BlueDuplex**。已信任证书的用户点 **安装** 即可升级，已有同版或更新版时点 **打开**。

只用媒体功能可跳过这一步。首次启用语音时，程序会核对内置安装包，将项目自签名证书添加到本地计算机的「受信任人」。信任对这台电脑的所有用户生效，并会在卸载后保留。语音版只安装给当前用户。

<details>
<summary>手动安装或移除证书</summary>

需要手动部署时，下载 [BlueDuplex-Voice-x64.zip](https://github.com/Ling-flame/BlueDuplex/releases/latest/download/BlueDuplex-Voice-x64.zip)。核对 `BlueDuplex.cer` 的指纹与发布页一致后，将它导入 **本地计算机 → 受信任人**，然后双击 `BlueDuplex.msix` 安装。不要选择「受信任的根证书颁发机构」。

如果安装失败或已卸载，并且这台电脑上没有其他用户需要语音版，可以按 Win + R，运行 `certlm.msc`，在 **受信任人 → 证书** 中找到 **Ling-flame BlueDuplex**。双击查看「详细信息」中的指纹，与对应发布页核对一致后，仅删除这一张证书。

</details>

## 在电脑玩游戏，用手机和队友说话

1. 把耳机和麦克风接到电脑，在 Windows 声音设置里确认能听到游戏声音，麦克风测试也有反应。优先使用有线或 USB 耳机，减少一次蓝牙传输和扬声器回声。
2. 在电脑 **语音通话** 一栏点手机旁的 **连接**。首次使用按系统提示授权。在手机蓝牙设置中打开这台电脑的 **通话** 或 **电话音频** 开关。
3. 用手机加入 Oopz 或其他语音应用的房间。在通话界面的音频输出菜单中选择 **蓝牙** 或电脑名称。让队友说一句话，再用电脑麦克风回话，确认双方都能听见。
4. 结束后点 **语音通话 → 断开**。需要继续在电脑听手机音乐时，可在 **媒体播放** 一栏连接。

这个功能使用手机系统的蓝牙通话通路，适用于允许把通话交给蓝牙耳机的应用。面板显示「已启用」表示电脑已向系统注册，实际声音去向由手机决定。某些应用会把语音当作媒体播放，可尝试下一节的方式，这时说话仍使用手机端麦克风。只允许使用听筒或手机扬声器的应用无法强制转接。

## 用电脑播放手机媒体

在 **媒体播放** 一栏点手机旁的 **连接**，再把手机的媒体输出切到电脑。此时手机播放音乐、视频和游戏时，声音会从电脑当前的播放设备传出。通话期间手机可能暂停媒体音频，结束通话后再按播放即可。

## 只在安卓手机上听电脑声音

1. 在手机打开 BlueDuplex，允许「附近设备」，选择已配对的电脑，点 **开始接收**。
2. 左键点电脑托盘图标，选择 **连接安卓**。如果出现 **安装内置虚拟声卡**，点击并按安装器提示操作，重启后重试。已有可用的 Steam Streaming Speakers 或 VB-CABLE 时可直接发送。
3. 点手机旁的 **发送**，在电脑上播放音乐。Windows 会自动选择虚拟扬声器，手机的媒体输出应选择本机扬声器或手机耳机。
4. 临时想在电脑听，可在 Windows 声音输出列表中选实体耳机。选回 Steam Streaming Speakers 或 CABLE Input 即可继续在手机听。在任一端点 **停止**，如果当前仍选中虚拟扬声器，电脑会恢复之前的输出。

## 常见问题

- **游戏里听不到队友，但音乐有声。** 检查手机的「通话」开关和语音房里的蓝牙输出。若手机还连着其他耳机，先确认语音实际选中了电脑。若其他程序正在接管手机通话，先断开它的通话连接。
- **能听到队友，对方听不到我。** 在手机上确认语音应用能访问麦克风、已开麦。在 Windows 的「更多声音设置」中，将要使用的耳机和麦克风分别设为默认通信设备。
- **电脑仍有某个应用出声。** 在 Windows 音量混合器中将该应用的输出设备改成「默认」。独立指定实体声卡的应用会忽略系统输出切换。
- **手机锁屏后停止接收。** 打开安卓端「后台运行设置」，按提示允许后台运行。支持锁定最近任务的手机还可以锁定 BlueDuplex 卡片。系统结束进程后需要重新开始接收。
- **电脑版里找不到语音通话。** 退出旧版，下载并打开最新 Windows 版。若有语音栏但找不到手机，请确认手机与电脑已配对并支持蓝牙通话。

## 致谢与许可

基于 [AudioPlaybackConnector](https://github.com/ysc3839/AudioPlaybackConnector) 开发。音频恢复部分参考 [AudioPlaybackConnector2](https://github.com/N0ahTM/AudioPlaybackConnector2)。内置的 VB-CABLE 来自 VB-Audio，采用捐赠软件模式，欢迎[支持原作者](https://www.vb-cable.com/)。[项目许可](LICENSE) · [音频恢复许可](capture/LICENSE) · [第三方声明](THIRD-PARTY-NOTICES.txt) · [构建说明](README.en.md#build)

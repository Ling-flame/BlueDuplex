# BlueDuplex

[简体中文](README.md) · [Downloads](https://github.com/Ling-flame/BlueDuplex/releases/latest)

Pair your phone with a Bluetooth-enabled Windows 10 version 2004 or newer x64 PC. Left-click the tray icon to connect. Click outside to dismiss the panel. Right-click for Bluetooth settings or Exit.

## Voice calls and gaming

Download **BlueDuplex-Windows-x64.zip** from [Releases](https://github.com/Ling-flame/BlueDuplex/releases/latest), extract and run BlueDuplex.exe. Stop any media transfers. Under **Voice calls**, choose **Trust & install** only if you trust the download. Approve the Windows administrator prompt. The bundled installer checks the MSIX, adds the project's self-signed signing certificate to **Local Machine → Trusted People** and installs Voice for the current user. Launch BlueDuplex from Start next time. If you decline, media playback still works.

The certificate stays on the machine after uninstall. To remove it, check that no user still needs Voice, open `certlm.msc` and remove only the Ling-flame BlueDuplex certificate matching the release fingerprint from Trusted People. The separate **BlueDuplex-Voice-x64.zip** is for manual installation.

Connect your headset and microphone to the PC. Under **Voice calls**, select your phone and grant access if prompted. Enable call audio for the PC in the phone’s Bluetooth settings. Join the voice room on your phone and select the PC or Bluetooth as the call output. Windows handles call audio and microphone input directly. Wired or USB headsets avoid another wireless hop.

The phone and app determine which routes are available. If an app plays voices as ordinary media, use Media playback and the phone microphone. Apps that force the earpiece or speaker cannot be redirected. Click Disconnect to release call audio.

## Media playback

The portable Windows ZIP and Voice installer both support these directions.

- **Phone to PC** — Click Connect under Media playback and select the PC as your phone’s media output. The Android app is optional for this direction.
- **PC to Android** — On Android 8 or newer, install BlueDuplex.apk, allow Nearby Devices, select the PC and tap Listen. On Windows choose Connect Android and Send. The app uses Steam Streaming Speakers or CABLE Input for phone-only playback. If both are missing, run the bundled VB-CABLE setup and restart Windows as directed. VB-CABLE is donationware from VB-Audio. Contributions are welcome at the [official site](https://www.vb-cable.com/).
- Choose a physical Windows output to listen locally and reselect the virtual output to resume on your phone. Stop restores the previous output when the virtual device is still selected. Set per-app output overrides to Default.

## Build

Run `./build-windows.ps1` from an x64 Developer PowerShell with MSVC, Windows SDK 10.0.22621 or newer, CMake, Ninja and Python 3. For an unsigned MSIX, follow with `./package-voice.ps1`. To build a signed bundle, set your own publisher in AppxManifest.xml and run `./build-windows.ps1 -CertificateThumbprint <thumbprint>` with a matching code-signing certificate in the current user's personal store. Distribute `build/BlueDuplex-Setup.exe` as `BlueDuplex.exe`. The smaller `build/BlueDuplex.exe` is the application inside the MSIX.

For Android, use JDK 17 with Android SDK 35 and Build Tools 35.0.0. Set JAVA_HOME and ANDROID_HOME and run `python android/build.py`. Sign the resulting APK with apksigner using your own key.

## Credits

Based on [AudioPlaybackConnector](https://github.com/ysc3839/AudioPlaybackConnector) with recovery derived from [AudioPlaybackConnector2](https://github.com/N0ahTM/AudioPlaybackConnector2). See [LICENSE](LICENSE), [capture/LICENSE](capture/LICENSE) and [third-party notices](THIRD-PARTY-NOTICES.txt).

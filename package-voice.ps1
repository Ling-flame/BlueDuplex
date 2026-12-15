# Run after build-windows.ps1 from a Developer PowerShell.
param([string]$CertificateThumbprint)
$ErrorActionPreference = 'Stop'
$out = Join-Path $PSScriptRoot 'build'
$stage = Join-Path $out 'voice-package'
New-Item -ItemType Directory -Force $stage | Out-Null
Copy-Item "$out/BlueDuplex.exe", "$PSScriptRoot/AppxManifest.xml", "$PSScriptRoot/THIRD-PARTY-NOTICES.txt", "$PSScriptRoot/LICENSE" -Destination $stage
# The ICO already contains PNGs. Reuse them without resampling.
$icon = [IO.File]::ReadAllBytes("$PSScriptRoot/AudioPlaybackConnector.ico")
for ($entry = 0; $entry -lt [BitConverter]::ToUInt16($icon,4); $entry++) {
    $offset = 6 + 16 * $entry
    if ($icon[$offset] -eq 0) { $name = 'Logo.png' }
    elseif ($icon[$offset] -eq 48) { $name = 'Icon.png' }
    else { continue }
    $start = [BitConverter]::ToUInt32($icon, $offset + 12)
    $size = [BitConverter]::ToUInt32($icon, $offset + 8)
    [IO.File]::WriteAllBytes("$stage/$name", $icon[$start..($start + $size - 1)])
}
$package = "$out/BlueDuplex.msix"
makeappx.exe pack /o /d $stage /p $package
if ($LASTEXITCODE) { throw 'MSIX packaging failed' }
if ($CertificateThumbprint) {
    $certificate = Get-Item -LiteralPath "Cert:\CurrentUser\My\$CertificateThumbprint"
    signtool.exe sign /fd SHA256 /sha1 $certificate.Thumbprint $package
    if ($LASTEXITCODE) { throw 'MSIX signing failed' }
    if ((Get-AuthenticodeSignature $package).SignerCertificate.Thumbprint -ne $certificate.Thumbprint) {
        throw 'Unexpected MSIX signer'
    }
    Export-Certificate -Cert $certificate -FilePath "$out/BlueDuplex.cer" | Out-Null
    # Compile the public leaf and the exact signed package digest into the launcher.
    $identity = ([xml](Get-Content "$stage/AppxManifest.xml" -Raw)).Package.Identity
    $hash = [Security.Cryptography.SHA256]::Create()
    try { $digest = $hash.ComputeHash([IO.File]::ReadAllBytes($package)) } finally { $hash.Dispose() }
    @"
constexpr BYTE certificate[] = { $($certificate.RawData -join ',') };
constexpr BYTE digest[] = { $($digest -join ',') };
constexpr wchar_t publisher[] = L"$($identity.Publisher)";
constexpr wchar_t name[] = L"$($identity.Name)";
constexpr unsigned short version[] = { $($identity.Version.Replace('.',',')) };
"@ | Set-Content "$out/VoiceBundle.g.h" -Encoding utf8
}

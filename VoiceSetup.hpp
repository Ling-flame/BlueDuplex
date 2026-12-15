#pragma once
#include <wincrypt.h>
#include <wil/resource.h>
#include <winrt/Windows.Management.Deployment.h>
#include <winrt/Windows.ApplicationModel.h>
#include "BundledSetup.hpp"
#pragma comment(lib, "crypt32")

namespace voice_setup {
#include "VoiceBundle.g.h"

inline void verify(std::span<const BYTE> data) {
    BYTE actual[32];
    DWORD length = sizeof(actual);
    winrt::check_bool(CryptHashCertificate2(L"SHA256", 0, nullptr, data.data(),
        static_cast<DWORD>(data.size()), actual, &length));
    if (length != sizeof(digest) || memcmp(actual, digest, length))
        throw winrt::hresult_error(TRUST_E_BAD_DIGEST);
}

inline auto payload() {
    auto data = bundled::bytes(FindResourceW(nullptr, MAKEINTRESOURCEW(402), RT_RCDATA));
    verify(data);
    return data;
}

inline bool trust(HCERTSTORE store, bool add) {
    wil::unique_cert_context cert(CertCreateCertificateContext(X509_ASN_ENCODING, certificate, sizeof(certificate)));
    winrt::check_bool(!!cert);
    wil::unique_cert_context found(CertFindCertificateInStore(store, X509_ASN_ENCODING,
        0, CERT_FIND_EXISTING, cert.get(), nullptr));
    if (found) {
        if (found.get()->cbCertEncoded != sizeof(certificate) ||
            memcmp(found.get()->pbCertEncoded, certificate, sizeof(certificate)))
            throw winrt::hresult_error(TRUST_E_SUBJECT_NOT_TRUSTED);
        return true;
    }
    if (GetLastError() != CRYPT_E_NOT_FOUND) winrt::throw_last_error();
    if (!add) return false;
    winrt::check_bool(CertAddCertificateContextToStore(store, cert.get(), CERT_STORE_ADD_NEW, nullptr));
    return true;
}

inline bool machineTrust(bool add) {
    wil::unique_hcertstore store(CertOpenStore(CERT_STORE_PROV_SYSTEM_W, 0, 0,
        CERT_SYSTEM_STORE_LOCAL_MACHINE |
        (add ? 0 : CERT_STORE_READONLY_FLAG | CERT_STORE_OPEN_EXISTING_FLAG), L"TrustedPeople"));
    if (!store && !add && GetLastError() == ERROR_FILE_NOT_FOUND) return false;
    winrt::check_bool(!!store);
    return trust(store.get(), add);
}

// The elevated process accepts no certificate, filename or destination from the caller.
inline HRESULT trustBundledSigner() noexcept {
    try {
        payload();
        machineTrust(true);
        return S_OK;
    } catch (...) { return winrt::to_hresult(); }
}

inline void requestTrust() {
    if (machineTrust(false)) return;
    DWORD result = bundled::runElevated(GetModuleFsPath(nullptr), L"--trust-voice", nullptr, SW_HIDE);
    winrt::check_hresult(static_cast<HRESULT>(result));
    if (!machineTrust(false)) throw winrt::hresult_error(TRUST_E_SUBJECT_NOT_TRUSTED);
}

inline winrt::hstring installedApp() {
    using namespace winrt::Windows::Management::Deployment;
    for (auto const& package : PackageManager().FindPackagesForUser(L"", name, publisher)) {
        auto id = package.Id();
        auto v = id.Version();
        const unsigned short current[] = {v.Major, v.Minor, v.Build, v.Revision};
        if (!std::lexicographical_compare(std::begin(current), std::end(current), std::begin(version), std::end(version)))
            return id.FamilyName() + L"!BlueDuplex";
    }
    return {};
}

// MSIX registration belongs to the original user, even if UAC used another admin account.
inline winrt::hstring install() {
    using namespace winrt::Windows::Management::Deployment;
    auto app = installedApp();
    if (!app.empty()) return app;
    auto data = payload();
    bundled::SetupDirectory dir;
    auto file = dir.path / L"BlueDuplex.msix";
    bundled::write(file, data);
    wchar_t url[4096];
    DWORD size = ARRAYSIZE(url);
    winrt::check_hresult(UrlCreateFromPathW(file.c_str(), url, &size, 0));
    auto uri = winrt::Windows::Foundation::Uri(url);
    requestTrust();
    auto result = PackageManager().AddPackageAsync(uri, nullptr, DeploymentOptions::None).get();
    winrt::check_hresult(result.ExtendedErrorCode());
    app = installedApp();
    if (app.empty()) throw winrt::hresult_error(HRESULT_FROM_WIN32(ERROR_INSTALL_FAILURE));
    return app;
}

inline void activate(winrt::hstring const& app) {
    auto manager = winrt::create_instance<IApplicationActivationManager>(CLSID_ApplicationActivationManager, CLSCTX_LOCAL_SERVER);
    DWORD pid;
    winrt::check_hresult(manager->ActivateApplication(app.c_str(), L"--show-voice", AO_NONE, &pid));
}
}

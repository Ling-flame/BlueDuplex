// Default to an in-memory store. Deployment is opt-in on a disposable GitHub VM.
#include "../pch.h"
namespace fs = std::filesystem;
#include "../Util.hpp"
#include "../VoiceSetup.hpp"
#include <cassert>

int main(int argc, char** argv) {
    try {
        winrt::init_apartment();
        auto data = voice_setup::payload();
        assert(!data.empty());
        try {
            voice_setup::verify(data.subspan(1));
            return 1;
        } catch (winrt::hresult_error const& e) {
            assert(e.code() == TRUST_E_BAD_DIGEST);
        }
        wil::unique_hcertstore memory(CertOpenStore(CERT_STORE_PROV_MEMORY, 0, 0, 0, nullptr));
        assert(memory && !voice_setup::trust(memory.get(), false));
        assert(voice_setup::trust(memory.get(), true));
        assert(voice_setup::trust(memory.get(), false));
        assert(voice_setup::trust(memory.get(), true));
        wil::unique_cert_context entry(CertEnumCertificatesInStore(memory.get(), nullptr));
        assert(entry && !CertEnumCertificatesInStore(memory.get(), entry.release()));
        printf("Verified %zu MSIX bytes, exact signer and repeat setup in memory.\n", data.size());
        if (argc == 2 && !strcmp(argv[1], "--test-deployment")) {
            if (!GetEnvironmentVariableW(L"GITHUB_ACTIONS", nullptr, 0) || !voice_setup::machineTrust(false)) return 1;
            assert(voice_setup::installedApp().empty());
            auto app = voice_setup::install();
            assert(!app.empty() && app == voice_setup::install());
            wprintf(L"Verified fresh and repeat installation of %s\n", app.c_str());
        }
    } catch (...) {
        printf("Setup check failed: 0x%08X\n", static_cast<unsigned>(winrt::to_hresult()));
        return 1;
    }
}

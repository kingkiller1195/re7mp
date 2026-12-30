#include "creator_pass.hpp"

#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#endif

namespace re7mp {

bool signature_good(const std::string& public_hex, const std::string& text_in, const std::string& pass) {
#ifdef _WIN32
    if (public_hex.size() != 128 || !pass_shape(pass)) return false;
    const auto bytes = [](const std::string& hex) {
        std::vector<uint8_t> v;
        const auto d = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; };
        for (size_t i = 0; i + 1 < hex.size(); i += 2) v.push_back(static_cast<uint8_t>(d(hex[i]) * 16 + d(hex[i + 1])));
        return v;
    };
    std::vector<uint8_t> blob(sizeof(BCRYPT_ECCKEY_BLOB)), xy = bytes(public_hex), sig = bytes(pass), hash(32);
    auto* head = reinterpret_cast<BCRYPT_ECCKEY_BLOB*>(blob.data());
    head->dwMagic = BCRYPT_ECDSA_PUBLIC_P256_MAGIC, head->cbKey = 32;
    blob.insert(blob.end(), xy.begin(), xy.end());
    std::string text = text_in;
    BCRYPT_ALG_HANDLE sha = nullptr, ec = nullptr;
    BCRYPT_HASH_HANDLE h = nullptr;
    BCRYPT_KEY_HANDLE key = nullptr;
    const bool good = BCryptOpenAlgorithmProvider(&sha, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0 && BCryptCreateHash(sha, &h, nullptr, 0, nullptr, 0, 0) >= 0 &&
                      BCryptHashData(h, reinterpret_cast<PUCHAR>(&text[0]), static_cast<ULONG>(text.size()), 0) >= 0 && BCryptFinishHash(h, hash.data(), 32, 0) >= 0 &&
                      BCryptOpenAlgorithmProvider(&ec, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) >= 0 &&
                      BCryptImportKeyPair(ec, nullptr, BCRYPT_ECCPUBLIC_BLOB, &key, blob.data(), static_cast<ULONG>(blob.size()), 0) >= 0 &&
                      BCryptVerifySignature(key, nullptr, hash.data(), 32, sig.data(), static_cast<ULONG>(sig.size()), 0) >= 0;
    if (key) BCryptDestroyKey(key);
    if (h) BCryptDestroyHash(h);
    if (ec) BCryptCloseAlgorithmProvider(ec, 0);
    if (sha) BCryptCloseAlgorithmProvider(sha, 0);
    return good;
#else
    (void)public_hex, (void)text_in, (void)pass;
    return false;
#endif
}

int pass_kind(uint64_t steam_id, const std::string& pass) {
    static const char kPublic[] = "66d74f226f34c2245ce3eb21d188b8a2c78cb8d78daf9faadef82c6d072ea67f904f86ba95c72a12c610570ad40ccb6a0a3b3fe650836c7f2723bfb24683a48f";
    if (steam_id == 0) return kPassNone;
    const std::string id = std::to_string(steam_id);
    return signature_good(kPublic, "re7mp creator pass 1:" + id, pass) ? kPassCreator : signature_good(kPublic, "re7mp re8 creator pass 1:" + id, pass) ? kPassRe8
         : signature_good(kPublic, "re7mp tester pass 1:" + id, pass) ? kPassTester : kPassNone;
}

}  // namespace re7mp

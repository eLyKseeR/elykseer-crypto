module;
/*
    eLyKseeR or LXR - cryptographic data archiving software
    https://github.com/eLyKseeR/elykseer-cpp
    Copyright (C) 2019-2026 Alexander Diemand

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <cctype>
#include <cstddef>
#include <memory>
#include <iostream>
#include <sstream>
#include <filesystem>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>
#include <locale.h>
#include <gpgme.h>


module lxr_gpg;


namespace lxr {

namespace {

struct Release {
    void operator()(gpgme_ctx_t c) const { gpgme_release(c); }
    void operator()(gpgme_data_t d) const { gpgme_data_release(d); }
    void operator()(gpgme_key_t k) const { gpgme_key_unref(k); }
};
using Context = std::unique_ptr<std::remove_pointer_t<gpgme_ctx_t>, Release>;
using Data = std::unique_ptr<std::remove_pointer_t<gpgme_data_t>, Release>;
using Key = std::unique_ptr<std::remove_pointer_t<gpgme_key_t>, Release>;

bool initialise_gpgme() {
    static const bool ok = [] {
        gpgme_check_version(nullptr);
        // the locale of the process is passed on, never changed: a library that sets
        // it affects all C and C++ code of the calling program
        gpgme_set_locale(nullptr, LC_CTYPE, setlocale(LC_CTYPE, nullptr));
#ifndef _WIN32
        gpgme_set_locale(nullptr, LC_MESSAGES, setlocale(LC_MESSAGES, nullptr));
#endif
        return gpgme_engine_check_version(GPGME_PROTOCOL_OpenPGP) == 0;
    }();
    return ok;
}

// the memory is referenced, not copied: s must outlive the data
Data data_from(std::string const & s) {
    gpgme_data_t d{nullptr};
    if (gpgme_data_new_from_mem(&d, s.data(), s.size(), 0)) { return {}; }
    return Data(d);
}

Data data_empty() {
    gpgme_data_t d{nullptr};
    if (gpgme_data_new(&d)) { return {}; }
    return Data(d);
}

std::string content(Data d) {
    size_t n = 0;
    char *p = gpgme_data_release_and_get_mem(d.release(), &n);
    if (p == nullptr) { return {}; }
    std::string s(p, n);
    gpgme_free(p);
    return s;
}

// the first key that matches a fingerprint, e-mail address or name
Key find_key(gpgme_ctx_t ctx, std::string const & pattern, bool secret) {
    gpgme_key_t k{nullptr};
    if (gpgme_get_key(ctx, pattern.c_str(), &k, secret)) { return {}; }
    return Key(k);
}

bool is_primary(Key const & k, std::string const & fpr) {
    if (! k || ! k->subkeys || ! k->subkeys->fpr) { return false; }
    std::string const primary{k->subkeys->fpr};
    if (primary.size() != fpr.size()) { return false; }
    for (size_t i = 0; i < fpr.size(); i++) {
        if (std::toupper(static_cast<unsigned char>(fpr[i])) !=
            std::toupper(static_cast<unsigned char>(primary[i]))) { return false; }
    }
    return true;
}

// the key with this fingerprint: names and addresses are ambiguous
Key key_by_fingerprint(gpgme_ctx_t ctx, std::string const & fpr, bool secret) {
    Key k = find_key(ctx, fpr, secret);
    if (! is_primary(k, fpr)) { return {}; }
    return k;
}

bool signed_by(gpgme_ctx_t ctx, gpgme_signature_t sig, std::string const & signer) {
    auto const status = gpgme_err_code(sig->status);
    if (status != GPG_ERR_NO_ERROR && status != GPG_ERR_KEY_EXPIRED) { return false; }
    if (sig->summary & (GPGME_SIGSUM_RED | GPGME_SIGSUM_KEY_REVOKED | GPGME_SIGSUM_SIG_EXPIRED)) { return false; }
    if (! sig->fpr) { return false; }
    // the signature is of a subkey possibly: look up whose it is
    Key const k = find_key(ctx, sig->fpr, false);
    return is_primary(k, signer) && ! k->revoked;
}

} // namespace

struct Gpg::pimpl {
    public:
    std::string sender;
    std::string last_error;
    std::unique_ptr<std::ostringstream> oss;
    std::unique_ptr<std::istringstream> iss{std::make_unique<std::istringstream>()};

    Context new_context() const {
        gpgme_ctx_t c{nullptr};
        if (! initialise_gpgme() || gpgme_new(&c)) { return {}; }
        if (! sender.empty()) { gpgme_set_sender(c, sender.c_str()); }
        return Context(c);
    }

    std::nullopt_t fail(std::string const & why) {
        last_error = why;
        return std::nullopt;
    }
};

Gpg::Gpg()
    : _pimpl(std::make_unique<pimpl>())
{
    initialise_gpgme();
}

Gpg::~Gpg() = default;


bool Gpg::has_public_key(std::string const & addr) const
{
    auto const ctx = _pimpl->new_context();
    return ctx && find_key(ctx.get(), addr, false);
}

bool Gpg::has_private_key(std::string const & addr) const
{
    auto const ctx = _pimpl->new_context();
    return ctx && find_key(ctx.get(), addr, true);
}

bool Gpg::set_sender(std::string const & addr) {
    auto const ctx = _pimpl->new_context();
    if (! ctx || gpgme_set_sender(ctx.get(), addr.c_str())) { return false; }
    _pimpl->sender = addr;
    return true;
}

std::optional<std::string> Gpg::encrypt_to_key(std::string const & addr, std::string const & msg)
{
    auto const ctx = _pimpl->new_context();
    if (! ctx) { return {}; }
    Key const key = find_key(ctx.get(), addr, false);
    Data const plain = data_from(msg);
    Data cipher = data_empty();
    if (! key || ! plain || ! cipher) { return {}; }
    gpgme_key_t recipients[] = { key.get(), nullptr };
    gpgme_set_armor(ctx.get(), 1);
    if (gpgme_op_encrypt(ctx.get(), recipients, GPGME_ENCRYPT_ALWAYS_TRUST, plain.get(), cipher.get())) { return {}; }
    gpgme_encrypt_result_t const result = gpgme_op_encrypt_result(ctx.get());
    if (! result || result->invalid_recipients) { return {}; }
    return content(std::move(cipher));
}

std::optional<std::string> Gpg::encrypt_to_key(std::string const & addr)
{
    if (! _pimpl->oss) { return {}; }
    return encrypt_to_key(addr, _pimpl->oss->str());
}

std::ostream& Gpg::ostream()
{
    _pimpl->oss = std::make_unique<std::ostringstream>();
    return *_pimpl->oss;
}

std::istream& Gpg::istream()
{
    return *_pimpl->iss;
}

std::optional<std::string> Gpg::decrypt_from_buffer(std::string const & buffer)
{
    auto const ctx = _pimpl->new_context();
    Data const cipher = data_from(buffer);
    Data plain = data_empty();
    if (! ctx || ! cipher || ! plain) { return {}; }
    if (gpgme_op_decrypt(ctx.get(), cipher.get(), plain.get())) { return {}; }
    return content(std::move(plain));
}

bool Gpg::decrypt_from_file(std::string const & fpath)
{
    if (! std::filesystem::exists(std::filesystem::path{fpath})) { return false; }
    auto const ctx = _pimpl->new_context();
    gpgme_data_t c{nullptr};
    if (! ctx || gpgme_data_new_from_file(&c, fpath.c_str(), 1)) { return false; }
    Data const cipher(c);
    Data plain = data_empty();
    if (! plain || gpgme_op_decrypt(ctx.get(), cipher.get(), plain.get())) { return false; }
    _pimpl->iss = std::make_unique<std::istringstream>(content(std::move(plain)));
    return true;
}

std::optional<std::string> Gpg::sign_encrypt(std::vector<std::string> const & recipients,
                                             std::string const & signer,
                                             std::string const & msg)
{
    _pimpl->last_error.clear();
    // without recipients gpgme would encrypt with a passphrase instead
    if (recipients.empty()) { return _pimpl->fail("no recipient"); }
    auto const ctx = _pimpl->new_context();
    if (! ctx) { return _pimpl->fail("GnuPG is not available"); }

    std::vector<Key> keys;
    std::vector<gpgme_key_t> list;
    for (auto const & fpr : recipients) {
        Key k = key_by_fingerprint(ctx.get(), fpr, false);
        if (! k) { return _pimpl->fail("no public key with fingerprint " + fpr); }
        list.push_back(k.get());
        keys.push_back(std::move(k));
    }
    list.push_back(nullptr);

    Key const own = key_by_fingerprint(ctx.get(), signer, true);
    if (! own) { return _pimpl->fail("no secret key with fingerprint " + signer); }
    if (gpgme_signers_add(ctx.get(), own.get())) { return _pimpl->fail("cannot sign with " + signer); }

    Data const plain = data_from(msg);
    Data cipher = data_empty();
    if (! plain || ! cipher) { return _pimpl->fail("out of memory"); }
    gpgme_set_armor(ctx.get(), 1);
    // no "encrypt-to" of the user's configuration: only the given recipients
    auto const flags = static_cast<gpgme_encrypt_flags_t>(GPGME_ENCRYPT_ALWAYS_TRUST | GPGME_ENCRYPT_NO_ENCRYPT_TO);
    auto const err = gpgme_op_encrypt_sign(ctx.get(), list.data(), flags, plain.get(), cipher.get());
    if (err) { return _pimpl->fail(std::string("cannot sign and encrypt: ") + gpgme_strerror(err)); }
    gpgme_encrypt_result_t const encrypted = gpgme_op_encrypt_result(ctx.get());
    if (! encrypted || encrypted->invalid_recipients) { return _pimpl->fail("a recipient key cannot be used"); }
    gpgme_sign_result_t const sig = gpgme_op_sign_result(ctx.get());
    if (! sig || sig->invalid_signers || ! sig->signatures) { return _pimpl->fail("cannot sign with " + signer); }
    return content(std::move(cipher));
}

std::optional<std::string> Gpg::decrypt_verify(std::string const & buffer, std::string const & signer)
{
    _pimpl->last_error.clear();
    auto const ctx = _pimpl->new_context();
    if (! ctx) { return _pimpl->fail("GnuPG is not available"); }
    Data const cipher = data_from(buffer);
    Data plain = data_empty();
    if (! cipher || ! plain) { return _pimpl->fail("out of memory"); }
    auto const err = gpgme_op_decrypt_verify(ctx.get(), cipher.get(), plain.get());
    if (err) { return _pimpl->fail(std::string("cannot decrypt: ") + gpgme_strerror(err)); }
    gpgme_verify_result_t const result = gpgme_op_verify_result(ctx.get());
    for (auto sig = result ? result->signatures : nullptr; sig; sig = sig->next) {
        if (signed_by(ctx.get(), sig, signer)) { return content(std::move(plain)); }
    }
    return _pimpl->fail("no good signature of " + signer);
}

std::string const & Gpg::error() const
{
    return _pimpl->last_error;
}

} // namespace

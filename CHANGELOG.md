# Changelog

All notable changes to this project are documented in this file.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project uses [Semantic Versioning](https://semver.org/).

## [3.1.0] - unreleased

### Added
- OpenPGP in OCaml, as a library of its own: `elykseer_crypto.gpg` with `Gpg.sign_encrypt`
  (several recipients, signed) and `Gpg.decrypt_verify` (only content signed by the expected
  key). Keys are named by their full fingerprint.
- `lxr::Gpg::sign_encrypt`, `decrypt_verify` and `error`

### Changed
- libgpg-error, libassuan and gpgme (LGPL) are built and linked as shared libraries; they are
  no longer part of `libelykseer-crypto.a`. C++ programs that use `lxr::Gpg` link gpgme.

### Fixed
- `lxr::Gpg` leaked contexts, keys and buffers, changed the locale of the process
  (`setlocale`), lost the sender set with `set_sender`, and could crash when `istream` or
  `encrypt_to_key` were used before there was a stream

## [3.0.3] - 2026-12-07

### Added
- sanitizers run in CI
- OCaml stubs to HMAC-SHA3-256

### Fixed
- HMAC-SHA3-256

## [3.0.2] - 2026-12-05

### Added
- HMAC-SHA3-256

## [3.0.1] - 2026-12-04

### Added
- Stream ciphers: ChaCha20 and AES-256-CTR (#18).

### Fixed
- Key `operator!=` now correctly reports inequality when any byte differs (#20).
- Hardened AES-CBC error handling and buffer bounds (#21).

### Security
- Zeroize keys and temporary buffers (#19).

## [3.0.0] - 2026-12-02

### Changed (API)
- `Key::fromHex(std::string const &)` now returns `bool` (true only if parsing succeeded).
  The string must be exactly `length()/4` hex digits (upper or lower case); otherwise it
  returns false and the key is left unchanged.
- `Key::fromBytes` now takes the buffer size: `bool fromBytes(unsigned char const *, size_t n)`.
  It returns false for a null pointer or if `n != length()/8`. The pointer-only overload is removed.
  Applies to `Key96`, `Key128`, `Key160` and `Key256`.
- `KeyNNN::keyFromHex` throws `std::invalid_argument` on invalid input.
- C bindings `fromhex_Key96/128/160/256` return `NULL` if the hex string cannot be parsed.

### Removed
- **Breaking:** the Crypto++ backend and its `ext/cryptopp` submodule. OpenSSL is now the only
  crypto library. Reasons: no upstream release since 8.9.0 (October 2023), and the unit tests
  ran far slower than with OpenSSL (22.7 s vs. 1.7 s on a MacBook Pro).
- The `USE_CRYPTOPP` and `USE_OPENSSL` CMake options and the `CRYPTOLIB` preprocessor macro.
  Drop these flags from build scripts; `-DUSE_CRYPTOPP=ON` no longer selects anything.
- The Crypto++ build steps in `ext/Makefile` and the CI workflows.

### Fixed
- Hex parsing accepted non-hex characters (`g`-`z`) and produced garbage key bytes.
- Hex parsing no longer reads beyond the input string for short inputs.

### Security
- Temporary buffers holding key material during hex parsing are wiped after use.

## [2.2.0] - 2026-10-04

- AES-GCM support (#15).
- Tests for random lists (#14).
- System randomness (#13).
- Fixes for AES-CBC (#3).
- Update to 2026 (#2); Forgejo runner (#1).

[2.3.0]: https://github.com/eLyKseeR/elykseer-crypto/compare/v2.2.0...v2.3.0
[2.2.0]: https://github.com/eLyKseeR/elykseer-crypto/compare/v2.1.1...v2.2.0

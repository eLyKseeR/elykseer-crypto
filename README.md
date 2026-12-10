# elykseer-crypto

![test badge](/badges/workflows/CI-nix.yaml/badge.svg?branch=main)

![test badge](https://code.sbclab.net/eLyKseeR/elykseer-crypto.git/badges/workflows/CI-nix.yaml/badge.svg?branch=main)

base library that provides cryptographic functions to _elykseer_ implementations

Mirrors: [Github](https://github.com/eLyKseeR/elykseer-crypto) [Gitlab](https://gitlab.com/elykseer/elykseer-crypto) [Codeberg](https://codeberg.org/elykseer/elykseer-crypto)

## compilation

* clone or update submodules

> `git submodule update --init

* add PGP key (for testing)

> gpg --recv-keys E2DFCA9AA83BA568AF39280999283F5327C5D38F

## language bindings

[`C++`](src/cpp)  the library is written in C++
[`C#`/`F#`](src/csharp)   _csharp_ / _.NET_ language bindings
[`OCaml`](src/ml) _OCaml_ language bindings
[`Haskell`](src/haskell) _Haskell_ language bindings

| algo | C++ |  C  | C# | OCaml | Haskell |  
| ---- | ---- | ---- | ---- | ---- | ---- |  
| AES-256-CBC | [√](src/cpp/aes.ixx) | [√](src/cpp/aes_cbindings.cpp) | [?](src/csharp/Aes.cs.md) | [√](src/ml/lib/aes256.ml) | [?](src/haskell/Aes.hs.md) |
| AES-256-GCM | [√](src/cpp/aes_gcm.ixx) | [√](src/cpp/aes_gcm_cbindings.cpp) | [?](src/csharp/AesGcm.cs.md) | [√](src/ml/lib/aes256gcm.ml) | [?](src/haskell/AesGcm.hs.md) |
| MD5 | [√](src/cpp/md5.ixx) | [√](src/cpp/md5_cbindings.cpp) | [?](src/csharp/Md5.cs.md) | [√](src/ml/lib/md5.ml) | [?](src/haskell/Md5.hs.md) |
| SHA3-256 | [√](src/cpp/sha3.ixx) | [√](src/cpp/sha3_cbindings.cpp) | [?](src/csharp/Sha3.cs.md) | [√](src/ml/lib/sha3_256.ml) | [?](src/haskell/Sha3.hs.md) |
| KEY128 | [√](src/cpp/key128.ixx) | [√](src/cpp/key128_cbindings.cpp) | [?](src/csharp/Key128.cs.md) | [√](src/ml/lib/key128.ml) | [?](src/haskell/Key128.hs.md) |
| KEY160 | [√](src/cpp/key160.ixx) | [√](src/cpp/key160_cbindings.cpp) | [?](src/csharp/Key160.cs.md) | [√](src/ml/lib/key160.ml) | [?](src/haskell/Key160.hs.md) |
| KEY256 | [√](src/cpp/key256.ixx) | [√](src/cpp/key256_cbindings.cpp) | [?](src/csharp/Key256.cs.md) | [√](src/ml/lib/key256.ml) | [?](src/haskell/Key256.hs.md) |
| Random | [√](src/cpp/random.ixx) | [√](src/cpp/random_cbindings.cpp) | [?](src/csharp/Random.cs.md) | [√](src/ml/lib/random.ml) | [?](src/haskell/Random.hs.md) |
| RandomList | [√](src/cpp/randlist.ixx) | [?](src/cpp/randlist_cbindings.cpp) | [?](src/csharp/RandList.cs.md) | [?](src/ml/lib/randlist.ml) | [?](src/haskell/RandList.hs.md) |
| HMAC | [√](src/cpp/hmac.ixx) | [√](src/cpp/hmac_cbindings.cpp) | [?](src/csharp/HMAC.cs.md) | [√](src/ml/lib/hmac.ml) | [?](src/haskell/HMAC.hs.md) |
| Base64 | [√](src/cpp/base64.ixx) | [√](src/cpp/base64_cbindings.cpp) | [?](src/csharp/Base64.cs.md) | [√](src/ml/lib/base64.ml) | [?](src/haskell/Base64.hs.md) |
| Stream ciphers (ChaCha20,AES-256-CTR) | [√](src/cpp/stream.ixx) | [√](src/cpp/stream_cbindings.cpp) | [?](src/csharp/Stream.cs.md) | [√](src/ml/lib/stream.ml) | [?](src/haskell/Stream.hs.md) |
| GnuPG | [√](src/cpp/gpg.ixx) | [√](src/cpp/gpg_cbindings.cpp) | [?](src/csharp/Gpg.cs.md) | [√](src/ml/gpg/gpg.ml) | [?](src/haskell/Gpg.hs.md) |


# cross compilation

```sh
cd build
cmake --fresh -DCMAKE_TOOLCHAIN_FILE=../support/Toolchain_Darwin_to_Windows.cmake -DCMAKE_BUILD_TYPE=Release -G Ninja ..
```

./test/cpp/utelykseer-crypto --show_progress
./test/cpp/utelykseer-crypto --log_level=unit_scope

# contributing

Contributions are welcome! Before submitting your first pull request, please review our
[Contributor License Agreement](CLA.md) (CLA). The CLA allows us to maintain _eLyKseeR_ under a
dual-licensing model (GPLv3 for open source use, with commercial licenses available for proprietary
applications). It is the same for all eLyKseeR repositories. See [CONTRIBUTING.md](CONTRIBUTING.md) for how to sign.

# copyright

Copyright 2019-2026 by Alexander Diemand

# license

This work is licensed under the 
[GNU General Public License v3](https://www.gnu.org/licenses/gpl.html)

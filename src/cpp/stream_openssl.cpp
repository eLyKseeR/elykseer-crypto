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

#include <cstring>
#include <memory>

#include "openssl/evp.h"

import lxr_key96;
import lxr_key256;


module lxr_stream;


namespace lxr {

struct StreamCipher::pimpl {
    ~pimpl() { if (_ctx) { EVP_CIPHER_CTX_free(_ctx); } }
    EVP_CIPHER_CTX *_ctx {nullptr};
    StreamKind _kind;
    unsigned char _nonce[12];
    bool _ok {false};
};

StreamCipher::StreamCipher(StreamKind kind, Key256 const & k, Key96 const & nonce)
    : _pimpl(new StreamCipher::pimpl)
{
    _pimpl->_kind = kind;
    memcpy(_pimpl->_nonce, nonce.bytes(), 12);
    _pimpl->_ctx = EVP_CIPHER_CTX_new();
    if (! _pimpl->_ctx) { return; }
    // cipher and key are set once; every xor_at() only sets the counter
    unsigned char iv[16] = {0};
    const EVP_CIPHER *c = (kind == StreamKind::ChaCha20) ? EVP_chacha20() : EVP_aes_256_ctr();
    _pimpl->_ok = EVP_EncryptInit_ex(_pimpl->_ctx, c, nullptr, k.bytes(), iv) == 1;
}

StreamCipher::~StreamCipher() = default;

bool StreamCipher::xor_at(std::uint64_t offset, unsigned char const *in, unsigned char *out, std::size_t len)
{
    pimpl & p = *_pimpl;
    if (! p._ok || (len > 0 && (! in || ! out))) { return false; }
    const bool chacha = p._kind == StreamKind::ChaCha20;
    const std::uint64_t bs = chacha ? 64 : 16;
    const std::uint64_t blk = offset / bs;
    if (blk > 0xffffffffULL || (len > 0 && (offset + len - 1) / bs > 0xffffffffULL)) { return false; }
    unsigned char iv[16];
    if (chacha) {   // 32-bit LE counter, then the nonce
        for (int i = 0; i < 4; i++) { iv[i] = (unsigned char)(blk >> (8 * i)); }
        memcpy(iv + 4, p._nonce, 12);
    } else {        // the nonce, then a 32-bit BE counter
        memcpy(iv, p._nonce, 12);
        for (int i = 0; i < 4; i++) { iv[12 + i] = (unsigned char)(blk >> (8 * (3 - i))); }
    }
    if (EVP_EncryptInit_ex(p._ctx, nullptr, nullptr, nullptr, iv) != 1) { return false; }   // keeps the key schedule
    int o = 0;
    if (const std::size_t skip = (std::size_t)(offset % bs)) {   // start inside a block
        unsigned char junk[64] = {0}, jout[64];
        if (EVP_EncryptUpdate(p._ctx, jout, &o, junk, (int)skip) != 1) { return false; }
    }
    for (std::size_t done = 0; done < len;) {
        const std::size_t n = len - done < (1u << 30) ? len - done : (1u << 30);
        if (EVP_EncryptUpdate(p._ctx, out + done, &o, in + done, (int)n) != 1 || (std::size_t)o != n) { return false; }
        done += n;
    }
    return true;
}

} // namespace

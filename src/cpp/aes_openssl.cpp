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

#include <iostream>
#include <memory>

#include "openssl/conf.h"
#include "openssl/evp.h"
#include "openssl/err.h"
#include "openssl/crypto.h"

#include "sizebounded/sizebounded.ipp"

import lxr_key128;
import lxr_key256;
import lxr_key;


module lxr_aes;


namespace lxr {

struct Aes::pimpl {
    pimpl() {};
    ~pimpl() { if (_ctx) { EVP_CIPHER_CTX_free(_ctx); _ctx = NULL; } };
    EVP_CIPHER_CTX *_ctx {nullptr};
    bool _ok {false};
    bool _finished {false};
};

Aes::~Aes()
{
    if (_pimpl) {
        _pimpl.reset();
    }
}

Aes::Aes()
    : _pimpl(new Aes::pimpl)
{
    EVP_add_cipher(EVP_aes_256_cbc());
    _pimpl->_ctx = EVP_CIPHER_CTX_new();
    
}

AesEncrypt::AesEncrypt(Key256 const & k, Key128 const & iv)
    : Aes()
{
    if (_pimpl->_ctx) {
        _pimpl->_ok = EVP_EncryptInit_ex(_pimpl->_ctx, EVP_aes_256_cbc(), nullptr, k.bytes(), iv.bytes()) == 1;
    }
}

int AesEncrypt::process(int inlen, sizebounded<unsigned char, Aes::datasz> & inoutbuf)
{
    if (!_pimpl->_ok || _pimpl->_finished || inlen < 0 || inlen > static_cast<int>(Aes::datasz)) { return -1; }
    int len = 0;
    unsigned char tbuf[Aes::datasz + EVP_MAX_BLOCK_LENGTH];
    CleanseOnDestruction cleanse{tbuf, sizeof(tbuf)};
    try {
        if (EVP_EncryptUpdate(_pimpl->_ctx, &tbuf[0], &len, inoutbuf.ptr(), inlen) == 1) {
            if (len < 0 || len > static_cast<int>(Aes::datasz)) { return -1; }
            inoutbuf.transform([&len,&tbuf](const int i, const char c)->char {
              if (i < len) { return tbuf[i]; }
              else { return '\0'; }
            });
        } else { return -1; }
    } catch (...) { return -1; }
    return len;
}

int AesEncrypt::finish(int inpos, sizebounded<unsigned char, Aes::datasz> & outbuf)
{
    if (!_pimpl->_ok || _pimpl->_finished || inpos < 0 || inpos > static_cast<int>(Aes::datasz)) { return -1; }
    _pimpl->_finished = true;
    int len = 0;
    unsigned char tbuf[EVP_MAX_BLOCK_LENGTH];
    CleanseOnDestruction cleanse{tbuf, sizeof(tbuf)};
    if (EVP_EncryptFinal(_pimpl->_ctx, tbuf, &len) == 1) {
        if (len < 0 || inpos > static_cast<int>(Aes::datasz) - len) { return -1; }
        outbuf.transform([&inpos,&len,&tbuf](const int i, const char c)->char {
            if (i >= inpos && i < len+inpos) { return tbuf[i-inpos]; }
            else { return c; }
        });
    } else { return -1; }
    return len;
}

AesDecrypt::AesDecrypt(Key256 const & k, Key128 const & iv)
    : Aes()
{
    if (_pimpl->_ctx) {
        _pimpl->_ok = EVP_DecryptInit_ex(_pimpl->_ctx, EVP_aes_256_cbc(), nullptr, k.bytes(), iv.bytes()) == 1;
    }
}

int AesDecrypt::process(int inlen, sizebounded<unsigned char, Aes::datasz> & inoutbuf)
{
    if (!_pimpl->_ok || _pimpl->_finished || inlen < 0 || inlen > static_cast<int>(Aes::datasz)) { return -1; }
    int len = 0;
    unsigned char tbuf[Aes::datasz + EVP_MAX_BLOCK_LENGTH];
    CleanseOnDestruction cleanse{tbuf, sizeof(tbuf)};
    if (EVP_DecryptUpdate(_pimpl->_ctx, &tbuf[0], &len, inoutbuf.ptr(), inlen) == 1) {
        if (len < 0 || len > static_cast<int>(Aes::datasz)) { return -1; }
        inoutbuf.transform([&len,&tbuf](const int i, const char c)->char {
              if (i < len) { return tbuf[i]; }
              else { return '\0'; }
          });
    } else { return -1; }
    return len;
}

int AesDecrypt::finish(int inpos, sizebounded<unsigned char, Aes::datasz> & outbuf)
{
    if (!_pimpl->_ok || _pimpl->_finished || inpos < 0 || inpos > static_cast<int>(Aes::datasz)) { return -1; }
    _pimpl->_finished = true;
    int len = 0;
    unsigned char tbuf[EVP_MAX_BLOCK_LENGTH];
    CleanseOnDestruction cleanse{tbuf, sizeof(tbuf)};
    if (EVP_DecryptFinal_ex(_pimpl->_ctx, tbuf, &len) == 1) {
        if (len < 0 || inpos > static_cast<int>(Aes::datasz) - len) { return -1; }
        outbuf.transform([&inpos,&len,&tbuf](const int i, const char c)->char {
        if (i >= inpos && i < len+inpos) { return tbuf[i-inpos]; }
        else { return c; }
        });
    } else { return -1; }
    return len;
}

} // namespace

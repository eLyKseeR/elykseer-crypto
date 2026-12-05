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

#include <cassert>
#include <cstddef>
#include <iostream>
#include <stdint.h>
#include <stdlib.h>
#include <string>
#include <cstring>
#include <cctype>

import lxr_random;


module lxr_key;


namespace lxr {

int hex2int(unsigned char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    } else if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    } else {
        return -1;
    }
}

unsigned char char2hex(unsigned char c) {
    if (c <= 9) {
        return c + '0';
    } else if (c <= 15) {
        return c + 'a' - 10;
    } else {
        return '?';
    }
}

int int2hex(unsigned char c) {
    unsigned char c1 = char2hex(c & 0x0f);
    unsigned char c2 = char2hex((c >> 4) & 0x0f);
    return (c2 << 8) | c1;
}

unsigned char const* Key::bytes() const
{
    return nullptr;
}

std::string Key::toHex() const
{
    const int alen = this->length() * 2 / 8;
    assert(alen <= 512*2);
    char buf[512*2+2]; // max alloc: 512 bit keys
    memset(buf, 0, 512*2+2);
    map([&buf](const int i, const unsigned char c) {
        int cc = int2hex(c);
        buf[2*i] = (cc >> 8) & 0xff;
        buf[2*i+1] = cc & 0xff;
    });
    return std::string(buf, alen);
}

bool Key::fromHex(std::string const &k)
{
    // strict: exact length and only hex digits; on failure the key is left unchanged
    unsigned char buf[512/8] = {0};
    if (k.length() / 2 > sizeof(buf) || k.length() % 2 != 0 || k.length() != length() / 4) { return false; }
    const size_t len_bytes = k.length() / 2;
    for (size_t i = 0; i < len_bytes; ++i) {
        const int hi = hex2int(std::tolower(static_cast<unsigned char>(k[i*2])));
        const int lo = hex2int(std::tolower(static_cast<unsigned char>(k[i*2+1])));
        if (hi < 0 || lo < 0) {
            memset(buf, 0, sizeof(buf));
            return false;
        }
        buf[i] = static_cast<unsigned char>((hi << 4) | lo);
    }
    const bool ok = fromBytes(buf, len_bytes);
    memset(buf, 0, sizeof(buf));
    return ok;
}

bool Key::fromBytes(unsigned char const *buf, size_t n)
{
    // n is the size of buf in bytes and must match the key size exactly
    if (!buf || length() <= 0 || length() % 8 != 0 || n != static_cast<size_t>(length() / 8)) { return false; }
    // transform visits exactly length()/8 bytes, which equals n
    transform([buf](const int i, const unsigned char) -> unsigned char { return buf[i]; });
    return true;
}

void Key::randomize()
{
    const int len = length() / 8;
    unsigned char buf[512/8]; // max alloc: 512 bit keys
    assert(len <= (int)sizeof(buf));
    Random::fill(buf, len);
    const bool ok = fromBytes(buf, len);
    memset(buf, 0, sizeof(buf));
    assert(ok); (void)ok;
}

std::ostream & operator<<(std::ostream & os, Key const & k)
{
    os << k.toHex();
    return os;
}

} // namespace

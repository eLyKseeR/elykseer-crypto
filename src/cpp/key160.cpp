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

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>

#include "sizebounded/sizebounded.hpp"
#include "sizebounded/sizebounded.ipp"
#include <openssl/crypto.h>

import lxr_key;


module lxr_key160;


namespace lxr {

struct Key160::pimpl {
    sizebounded<unsigned char, 160/8> _buffer;
    ~pimpl() { OPENSSL_cleanse(const_cast<unsigned char*>(_buffer.ptr()), _buffer.size()); }
};


Key160::Key160(bool noinit)
{
    if (!noinit) {
        _pimpl.reset(new Key160::pimpl);
        randomize();
    }
}

Key160::~Key160() = default;

Key160::Key160(Key160 const & o)
{
    if (o._pimpl) {
        _pimpl.reset(new Key160::pimpl);
        _pimpl->_buffer = o._pimpl->_buffer;
    }
}

Key160 & Key160::operator=(Key160 const & o)
{
    if (this != &o && o._pimpl) {
        _pimpl.reset(new Key160::pimpl);
        _pimpl->_buffer = o._pimpl->_buffer;
    }
    return *this;
}

Key160 Key160::keyFromHex(std::string const &s)
{
    Key160 key{true};
    if (!key.fromHex(s)) { throw std::invalid_argument("invalid hex key"); }
    return std::move(key);
}


unsigned char const* Key160::bytes() const
{
    if (! _pimpl) { throw("uninitialised"); }
    return _pimpl->_buffer.ptr();
}

void Key160::map(std::function<void(const int, const unsigned char)> f) const
{
    if (! _pimpl) { throw("uninitialised"); }
    _pimpl->_buffer.map(f);
}

void Key160::zip(Key160 const & other, std::function<void(const unsigned char, const unsigned char)> f) const
{
    if (! _pimpl) { throw("uninitialised"); }
    _pimpl->_buffer.zip(f, other._pimpl->_buffer);
}

void Key160::transform(std::function<unsigned char(const int, const unsigned char)> f)
{
    if (! _pimpl) { throw("uninitialised"); }
    _pimpl->_buffer.transform(f);
}

bool Key160::fromHex(std::string const &h)
{
    return Key::fromHex(h);
}

bool Key160::fromBytes(unsigned char const *h, size_t n)
{
    if (!h || n != static_cast<size_t>(length() / 8)) { return false; }
    _pimpl.reset(new Key160::pimpl);
    return Key::fromBytes(h, n);
}

bool Key160::operator==(Key160 const & other) const
{
    if (! _pimpl) { throw("uninitialised"); }
    if (length() != other.length()) { return false; }
    bool res = true;
    zip(other, [&res](const unsigned char c1, const unsigned char c2) {
        res &= (c1 == c2);
    });
    return res;
}

bool Key160::operator!=(Key160 const & other) const
{
    if (! _pimpl) { throw("uninitialised"); }
    if (length() != other.length()) { return true; }
    bool res = true;
    zip(other, [&res](const unsigned char c1, const unsigned char c2) {
        res &= (c1 != c2);
    });
    return res;
}

} // namespace

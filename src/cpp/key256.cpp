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


module lxr_key256;


namespace lxr {

struct Key256::pimpl {
    sizebounded<unsigned char, 256/8> _buffer;
    ~pimpl() { OPENSSL_cleanse(const_cast<unsigned char*>(_buffer.ptr()), _buffer.size()); }
};


Key256::Key256(bool noinit)
{
    if (!noinit) {
        _pimpl.reset(new Key256::pimpl);
        randomize();
    }
}

Key256::~Key256() = default;

Key256::Key256(Key256 const & o)
{
    if (o._pimpl) {
        _pimpl.reset(new Key256::pimpl);
        _pimpl->_buffer = o._pimpl->_buffer;
    }
}

Key256 & Key256::operator=(Key256 const & o)
{
    if (this != &o && o._pimpl) {
        _pimpl.reset(new Key256::pimpl);
        _pimpl->_buffer = o._pimpl->_buffer;
    }
    return *this;
}

Key256 Key256::keyFromHex(std::string const &s)
{
    Key256 key{true};
    if (!key.fromHex(s)) { throw std::invalid_argument("invalid hex key"); }
    return std::move(key);
}


unsigned char const* Key256::bytes() const
{
    if (! _pimpl) { throw("uninitialised"); }
    return _pimpl->_buffer.ptr();
}

void Key256::map(std::function<void(const int, const unsigned char)> f) const
{
    if (! _pimpl) { throw("uninitialised"); }
    _pimpl->_buffer.map(f);
}

void Key256::zip(Key256 const &other, std::function<void(const unsigned char, const unsigned char)> f) const
{
    if (! _pimpl) { throw("uninitialised"); }
    _pimpl->_buffer.zip(f, other._pimpl->_buffer);
}

void Key256::transform(std::function<unsigned char(const int, const unsigned char)> f)
{
    if (! _pimpl) { throw("uninitialised"); }
    _pimpl->_buffer.transform(f);
}

bool Key256::fromHex(std::string const &h)
{
    return Key::fromHex(h);
}

bool Key256::fromBytes(unsigned char const *h, size_t n)
{
    if (!h || n != static_cast<size_t>(length() / 8)) { return false; }
    _pimpl.reset(new Key256::pimpl);
    return Key::fromBytes(h, n);
}

bool Key256::operator==(Key256 const & other) const
{
    if (! _pimpl) { throw("uninitialised"); }
    if (length() != other.length()) { return false; }
    bool res = true;
    zip(other, [&res](const unsigned char c1, const unsigned char c2) {
        res &= (c1 == c2);
    });
    return res;
}

bool Key256::operator!=(Key256 const & other) const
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

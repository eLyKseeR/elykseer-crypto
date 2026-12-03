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

#ifndef BOOST_ALL_DYN_LINK
#define BOOST_ALL_DYN_LINK
#endif

#include <iostream>
#include <stdexcept>
#include <string>

#include "boost/test/unit_test.hpp"

#include "sizebounded/sizebounded.ipp"

import lxr_key128;


BOOST_AUTO_TEST_SUITE( utKey128 )

// Test case: verify that key is random
BOOST_AUTO_TEST_CASE( new_key_is_random )
{
    lxr::Key128 k1;
    char buffer[128]; 
    {
        lxr::Key128 k2;
        if (k1 == k2)
            std::clog << "? keys different: " << k1.toHex() << " - " << k2.toHex() << std::endl;
        BOOST_CHECK_NE(k1, k2);
    }
}

// Test case: key length is 128 bits
BOOST_AUTO_TEST_CASE( key_length )
{
    lxr::Key128 k;
    BOOST_CHECK_EQUAL(k.length(), 128);
	BOOST_CHECK_EQUAL(k.toHex().size(), 128 / 8 * 2);
}

// Test case: strict hex parsing
BOOST_AUTO_TEST_CASE( from_hex_strict )
{
    lxr::Key128 k;
    const std::string before = k.toHex();
    BOOST_CHECK(!k.fromHex(""));
    BOOST_CHECK(!k.fromHex(std::string(31, 'a')));           // odd length
    BOOST_CHECK(!k.fromHex(std::string(30, 'a')));           // too short
    BOOST_CHECK(!k.fromHex(std::string(34, 'a')));           // too long
    BOOST_CHECK(!k.fromHex(std::string(31, 'a') + "g"));     // non-hex char
    const unsigned char raw[16] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
    BOOST_CHECK(!k.fromBytes(nullptr, 16));
    BOOST_CHECK(!k.fromBytes(raw, 15));                      // wrong size
    BOOST_CHECK(!k.fromBytes(raw, 17));
    BOOST_CHECK_EQUAL(k.toHex(), before);                    // unchanged on failure
    BOOST_CHECK(k.fromHex("0123456789ABCDEFabcdef0123456789"));
    BOOST_CHECK_EQUAL(k.toHex(), "0123456789abcdefabcdef0123456789");
    BOOST_CHECK(k.fromBytes(raw, 16));                       // zero bytes inside are fine
    BOOST_CHECK_EQUAL(k.toHex(), "000102030405060708090a0b0c0d0e0f");
    BOOST_CHECK_THROW(lxr::Key128::keyFromHex("zz"), std::invalid_argument);
}

// Test case in C: verify that key is random
BOOST_AUTO_TEST_CASE( c_new_key_is_random )
{
    CKey128 *k1 = mk_Key128();
    CKey128 *k2 = mk_Key128();
	unsigned char buf[32];
    BOOST_CHECK(tohex_Key128(k1, buf, 32));
    std::string h1{(const char*)buf,32};
    BOOST_CHECK(tohex_Key128(k2, buf, 32));
    std::string h2{(const char*)buf,32};
	BOOST_CHECK_NE(h1, h2);
    release_Key128(k1); release_Key128(k2);
}

// Test case in C: key length is 128 bits
BOOST_AUTO_TEST_CASE( c_key_length )
{
    CKey128 *k = mk_Key128();
	BOOST_CHECK_EQUAL(len_Key128(k), 128);
    release_Key128(k);
}

// Test case in C: bytes(fromhex(tohex(k)))==bytes(k)
BOOST_AUTO_TEST_CASE( c_fromhex_regenerates_key )
{
    CKey128 *k1 = mk_Key128();
	unsigned char buf[32];
    BOOST_CHECK(tohex_Key128(k1, buf, 32));
    std::string h1{(const char*)buf,32};
    CKey128 *k2 = fromhex_Key128(h1.c_str());
    BOOST_CHECK(tohex_Key128(k2, buf, 32));
    std::string h2{(const char*)buf,32};
    BOOST_CHECK_EQUAL(h1, h2);
    release_Key128(k1); release_Key128(k2);
}

// Test case in C: hex string of wrong length is rejected
BOOST_AUTO_TEST_CASE( c_fromhex_wrong_length )
{
    BOOST_CHECK(fromhex_Key128("") == nullptr);
    BOOST_CHECK(fromhex_Key128("00") == nullptr);
    BOOST_CHECK(fromhex_Key128(std::string(32-1, '0').c_str()) == nullptr);
    BOOST_CHECK(fromhex_Key128(std::string(32+1, '0').c_str()) == nullptr);
    BOOST_CHECK(fromhex_Key128(nullptr) == nullptr);
    CKey128 *k = fromhex_Key128(std::string(32, '0').c_str());
    BOOST_REQUIRE(k != nullptr);
    release_Key128(k);
}

BOOST_AUTO_TEST_SUITE_END()
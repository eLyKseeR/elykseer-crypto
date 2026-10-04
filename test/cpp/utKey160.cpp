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

#include "boost/test/unit_test.hpp"

#include "sizebounded/sizebounded.ipp"

import lxr_key160;


BOOST_AUTO_TEST_SUITE( utKey160 )
// Test case: verify that key is random
BOOST_AUTO_TEST_CASE( new_key_is_random )
{
    lxr::Key160 k1;
    {
        lxr::Key160 k2;
        BOOST_CHECK_NE(k1, k2);
    }
}

// Test case: key length is 160 bits
BOOST_AUTO_TEST_CASE( key_length )
{
    lxr::Key160 k;
	BOOST_CHECK_EQUAL(k.toHex().size(), 160 / 8 * 2);
}

// Test case in C: verify that key is random
BOOST_AUTO_TEST_CASE( c_new_key_is_random )
{
    CKey160 *k1 = mk_Key160();
    CKey160 *k2 = mk_Key160();
	unsigned char buf[40];
    BOOST_CHECK(tohex_Key160(k1, buf, 40));
    std::string h1{(const char*)buf, 40};
    BOOST_CHECK(tohex_Key160(k2, buf, 40));
    std::string h2{(const char*)buf, 40};
	BOOST_CHECK_NE(h1, h2);
    release_Key160(k1); release_Key160(k2);
}

// Test case in C: key length is 160 bits
BOOST_AUTO_TEST_CASE( c_key_length )
{
    CKey160 *k = mk_Key160();
	BOOST_CHECK_EQUAL(len_Key160(k), 160);
    release_Key160(k);
}

// Test case in C: bytes(fromhex(tohex(k)))==bytes(k)
BOOST_AUTO_TEST_CASE( c_fromhex_regenerates_key )
{
    CKey160 *k1 = mk_Key160();
	unsigned char buf[40];
    BOOST_CHECK(tohex_Key160(k1, buf, 40));
    std::string h1{(const char*)buf, 40};
    CKey160 *k2 = fromhex_Key160(h1.c_str());
    BOOST_CHECK(tohex_Key160(k2, buf, 40));
    std::string h2{(const char*)buf, 40};
    BOOST_CHECK_EQUAL(h1, h2);
    release_Key160(k1); release_Key160(k2);
}

// Test case in C: hex string of wrong length is rejected
BOOST_AUTO_TEST_CASE( c_fromhex_wrong_length )
{
    BOOST_CHECK(fromhex_Key160("") == nullptr);
    BOOST_CHECK(fromhex_Key160("00") == nullptr);
    BOOST_CHECK(fromhex_Key160(std::string(40-1, '0').c_str()) == nullptr);
    BOOST_CHECK(fromhex_Key160(std::string(40+1, '0').c_str()) == nullptr);
    BOOST_CHECK(fromhex_Key160(nullptr) == nullptr);
    CKey160 *k = fromhex_Key160(std::string(40, '0').c_str());
    BOOST_REQUIRE(k != nullptr);
    release_Key160(k);
}

BOOST_AUTO_TEST_SUITE_END()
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

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "boost/test/unit_test.hpp"

#include "sizebounded/sizebounded.ipp"

import lxr_stream;
import lxr_key96;
import lxr_key256;


namespace {

using bytes = std::vector<unsigned char>;

bytes unhex(std::string const & h)
{
  bytes r;
  for (size_t i = 0; i + 1 < h.size(); i += 2) {
    r.push_back((unsigned char)std::stoi(h.substr(i, 2), nullptr, 16));
  }
  return r;
}

bytes xor_at(lxr::StreamKind kind, lxr::Key256 const & k, lxr::Key96 const & n, uint64_t off, bytes const & in)
{
  lxr::StreamCipher c(kind, k, n);
  bytes out(in.size());
  BOOST_REQUIRE(c.xor_at(off, in.data(), out.data(), in.size()));
  return out;
}

}

BOOST_AUTO_TEST_SUITE(Stream)

// RFC 8439 2.4.2: the block counter is 1, i.e. byte offset 64
BOOST_AUTO_TEST_CASE(chacha20_rfc8439)
{
  lxr::Key256 k = lxr::Key256::keyFromHex("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f");
  lxr::Key96 n = lxr::Key96::keyFromHex("000000000000004a00000000");
  std::string s = "Ladies and Gentlemen of the class of '99: If I could offer you only one tip for the future, sunscreen would be it.";
  bytes ct = xor_at(lxr::StreamKind::ChaCha20, k, n, 64, bytes(s.begin(), s.end()));
  bytes exp = unhex("6e2e359a2568f98041ba0728dd0d6981e97e7aec1d4360c20a27afccfd9fae0bf91b65c5524733ab8f593dabcd62b3571639d624e65152ab8f530c359f0861d807ca0dbf500d6a6156a38e088a22b65e52bc514d16ccf806818ce91ab77937365af90bbf74a35be6b40b8eedf2785e42874d");
  BOOST_CHECK(ct == exp);
}

// NIST SP 800-38A F.5.5: initial counter block f0f1..fcfdfeff = nonce f0..fb, counter 0xfcfdfeff
BOOST_AUTO_TEST_CASE(aes256ctr_nist)
{
  lxr::Key256 k = lxr::Key256::keyFromHex("603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4");
  lxr::Key96 n = lxr::Key96::keyFromHex("f0f1f2f3f4f5f6f7f8f9fafb");
  bytes pt = unhex("6bc1bee22e409f96e93d7e117393172aae2d8a571e03ac9c9eb76fac45af8e51");
  bytes ct = xor_at(lxr::StreamKind::Aes256Ctr, k, n, 0xfcfdfeffULL * 16, pt);
  BOOST_CHECK(ct == unhex("601ec313775789a5b7a7f504bbf3d228f443e3ca4d62b59aca84e990cacaf5c5"));
}

// xor_at(o, ...) equals the slice [o, o+len) of one run from 0, for any alignment; in == out works
BOOST_AUTO_TEST_CASE(offsets_consistent)
{
  lxr::Key256 k; lxr::Key96 n;
  for (auto kind : { lxr::StreamKind::ChaCha20, lxr::StreamKind::Aes256Ctr }) {
    bytes zero(5000, 0);
    bytes whole = xor_at(kind, k, n, 0, zero);
    BOOST_CHECK(whole != zero);
    lxr::StreamCipher c(kind, k, n);   // one object, many seeks
    for (uint64_t off : { 0, 1, 15, 16, 17, 63, 64, 65, 1000, 4095 }) {
      for (size_t len : { 0, 1, 15, 16, 17, 63, 64, 65, 900 }) {
        if (off + len > whole.size()) continue;
        bytes buf(zero.begin() + off, zero.begin() + off + len);
        BOOST_REQUIRE(c.xor_at(off, buf.data(), buf.data(), len));
        BOOST_CHECK(bytes(whole.begin() + off, whole.begin() + off + len) == buf);
      }
    }
  }
}

// XOR twice restores the data; different nonces or keys give different streams
BOOST_AUTO_TEST_CASE(roundtrip_and_independence)
{
  lxr::Key256 k, k2; lxr::Key96 n, n2;
  bytes pt(777); for (size_t i = 0; i < pt.size(); i++) pt[i] = (unsigned char)(i * 7);
  for (auto kind : { lxr::StreamKind::ChaCha20, lxr::StreamKind::Aes256Ctr }) {
    bytes ct = xor_at(kind, k, n, 123, pt);
    BOOST_CHECK(ct != pt);
    BOOST_CHECK(xor_at(kind, k, n, 123, ct) == pt);
    BOOST_CHECK(xor_at(kind, k, n2, 123, pt) != ct);
    BOOST_CHECK(xor_at(kind, k2, n, 123, pt) != ct);
  }
}

BOOST_AUTO_TEST_CASE(errors)
{
  lxr::Key256 k; lxr::Key96 n;
  lxr::StreamCipher c(lxr::StreamKind::Aes256Ctr, k, n);
  unsigned char b[16] = {0};
  BOOST_CHECK(!c.xor_at(0, nullptr, b, 16));
  BOOST_CHECK(c.xor_at(0, nullptr, nullptr, 0));
  BOOST_CHECK(!c.xor_at(16ULL * 0x100000000ULL, b, b, 1));   // 32-bit block counter exhausted
  BOOST_CHECK(c.xor_at(16ULL * 0xffffffffULL, b, b, 16));
  BOOST_CHECK(!c.xor_at(16ULL * 0xffffffffULL, b, b, 17));
}

BOOST_AUTO_TEST_CASE(c_binding)
{
  CKey256 *k = mk_Key256(); CKey96 *n = mk_Key96();
  BOOST_CHECK(mk_StreamCipher(2, k, n) == nullptr);
  BOOST_CHECK(mk_StreamCipher(0, nullptr, n) == nullptr);
  for (int kind = 0; kind < 2; kind++) {
    CStreamCipher *c = mk_StreamCipher(kind, k, n);
    BOOST_REQUIRE(c != nullptr);
    unsigned char buf[100]; for (int i = 0; i < 100; i++) buf[i] = (unsigned char)i;
    unsigned char orig[100]; memcpy(orig, buf, 100);
    BOOST_CHECK(xor_at_StreamCipher(c, 5, buf, buf, 100));
    BOOST_CHECK(memcmp(buf, orig, 100) != 0);
    BOOST_CHECK(xor_at_StreamCipher(c, 5, buf, buf, 100));
    BOOST_CHECK(memcmp(buf, orig, 100) == 0);
    release_StreamCipher(c);
  }
  release_Key256(k); release_Key96(n);
}

BOOST_AUTO_TEST_SUITE_END()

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

#include <cstdint>

#include "lxr-cbindings.hpp"

import lxr_key96;
import lxr_key256;


module lxr_stream;


// nothing in here may throw: callers are C

extern "C" EXPORT
CStreamCipher* mk_StreamCipher(int kind, CKey256 *k, CKey96 *nonce)
{
  if (!k || !nonce || (kind != 0 && kind != 1)) return nullptr;
  try {
    auto r = new lxr::StreamCipher(kind == 0 ? lxr::StreamKind::ChaCha20 : lxr::StreamKind::Aes256Ctr,
                                   *((lxr::Key256*)k->ptr), *((lxr::Key96*)nonce->ptr));
    CStreamCipher *cl = new CStreamCipher; cl->ptr = r;
    return cl;
  } catch (...) { return nullptr; }
}

extern "C" EXPORT
void release_StreamCipher(CStreamCipher *cl)
{
  if (cl) {
    delete (lxr::StreamCipher*)(cl->ptr);
    delete cl;
  }
}

extern "C" EXPORT
bool xor_at_StreamCipher(CStreamCipher *cl, unsigned long long offset, const unsigned char *in, unsigned char *out, unsigned long len)
{
  if (!cl || !cl->ptr) return false;
  return ((lxr::StreamCipher*)(cl->ptr))->xor_at(offset, in, out, len);
}

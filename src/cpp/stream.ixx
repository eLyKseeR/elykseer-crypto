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
#include <cstdint>
#include <memory>

import lxr_key96;
import lxr_key256;


export module lxr_stream;


export namespace lxr {

enum class StreamKind : int { ChaCha20 = 0, Aes256Ctr = 1 };

/*
   Random-access stream cipher (XOR with a keystream), for sealing data in memory.
   Not authenticated: use AesGcm for data that leaves the process.

   keystream byte i of the message (key, nonce):
     ChaCha20   RFC 8439, block counter 0 at byte 0 (IV = 32-bit LE counter || nonce)
     Aes256Ctr  AES-256 of (nonce || 32-bit BE counter), counter 0 at byte 0
   The counter has 32 bits: offsets >= 256 GiB (ChaCha20) or 64 GiB (Aes256Ctr) are rejected.

   One object per thread; xor_at() is not thread-safe. A (key, nonce) pair must never
   protect two different messages. Nothing throws.
*/
class StreamCipher
{
   public:
      StreamCipher(StreamKind kind, Key256 const & k, Key96 const & nonce);
      ~StreamCipher();
      // out[i] = in[i] ^ keystream[offset + i], i < len; in == out is allowed
      // (partial overlap is not); returns false on error, out is then unspecified
      bool xor_at(std::uint64_t offset, unsigned char const *in, unsigned char *out, std::size_t len);
      struct pimpl;   // opaque; public only so that the backend helpers can name it
   private:
      std::unique_ptr<pimpl> _pimpl;
      StreamCipher(StreamCipher const &) = delete;
      StreamCipher & operator=(StreamCipher const &) = delete;
};

} // namespace

// C binding interface
#include "lxr-cbindings.hpp"

extern "C" {

export struct CStreamCipher {
   void *ptr;
};

// kind: 0 = ChaCha20, 1 = AES-256-CTR; nullptr on bad arguments
export CStreamCipher* mk_StreamCipher(int kind, CKey256 *k, CKey96 *nonce);

export void release_StreamCipher(CStreamCipher *cl);

// returns false on error
export bool xor_at_StreamCipher(CStreamCipher *cl, unsigned long long offset, const unsigned char *in, unsigned char *out, unsigned long len);

}

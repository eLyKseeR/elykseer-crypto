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
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "lxr-cbindings.hpp"


module lxr_gpg;


namespace {

// a copy of s for the caller, to be freed with gpg_Free
char* copy_out(std::string const & s, int *len)
{
    char *p = static_cast<char*>(std::malloc(s.size() + 1));
    if (p == nullptr) { *len = 0; return nullptr; }
    std::memcpy(p, s.data(), s.size());
    p[s.size()] = '\0';
    *len = static_cast<int>(s.size());
    return p;
}

} // namespace

// Both functions return 1 with the result in *out, or 0 with the reason in *out.
// *out may contain zero bytes; its length is *olen. Free it with gpg_Free.

extern "C" EXPORT
int gpg_SignEncrypt(int nrecipients, const char * const recipients[], const char *signer,
                    int mlen, const char *m, char **out, int *olen)
{
    lxr::Gpg gpg;
    std::vector<std::string> const to(recipients, recipients + nrecipients);
    auto const res = gpg.sign_encrypt(to, signer, std::string(m, mlen));
    *out = copy_out(res ? *res : gpg.error(), olen);
    return res && *out ? 1 : 0;
}

extern "C" EXPORT
int gpg_DecryptVerify(int clen, const char *c, const char *signer, char **out, int *olen)
{
    lxr::Gpg gpg;
    auto const res = gpg.decrypt_verify(std::string(c, clen), signer);
    *out = copy_out(res ? *res : gpg.error(), olen);
    return res && *out ? 1 : 0;
}

extern "C" EXPORT
void gpg_Free(char *p)
{
    std::free(p);
}

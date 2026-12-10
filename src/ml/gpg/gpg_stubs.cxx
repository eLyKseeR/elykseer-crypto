// OCaml includes
extern "C" {
#include <caml/mlvalues.h>
#include <caml/memory.h>
#include <caml/alloc.h>
#include <caml/signals.h>
} //extern C

// C++ includes
#include <string>
#include <vector>

// from libelykseer-crypto (gpg_cbindings.cpp)
extern "C" {
int gpg_SignEncrypt(int nrecipients, const char * const recipients[], const char *signer,
                    int mlen, const char *m, char **out, int *olen);
int gpg_DecryptVerify(int clen, const char *c, const char *signer, char **out, int *olen);
void gpg_Free(char *p);
}

// the pair (succeeded, result or reason); frees out
static value outcome(int ok, char *out, int olen)
{
    CAMLparam0();
    CAMLlocal2(text, pair);
    text = out ? caml_alloc_initialized_string(olen, out) : caml_copy_string("out of memory");
    gpg_Free(out);
    pair = caml_alloc_tuple(2);
    Store_field(pair, 0, Val_bool(ok));
    Store_field(pair, 1, text);
    CAMLreturn(pair);
}

static std::string copy_of(value v)
{
    return std::string(String_val(v), caml_string_length(v));
}

/*
 *   cpp_gpg_sign_encrypt : string array -> string -> string -> bool * string
 */
extern "C" {
value cpp_gpg_sign_encrypt(value vrecipients, value vsigner, value vmsg)
{
    CAMLparam3(vrecipients, vsigner, vmsg);
    // copies: GnuPG may take long (it may ask for a passphrase), the OCaml
    // runtime is released meanwhile and may move its values
    std::vector<std::string> recipients;
    for (mlsize_t i = 0; i < Wosize_val(vrecipients); i++) {
        recipients.push_back(copy_of(Field(vrecipients, i)));
    }
    std::vector<const char*> list;
    for (auto const & r : recipients) { list.push_back(r.c_str()); }
    const std::string signer = copy_of(vsigner);
    const std::string msg = copy_of(vmsg);
    char *out = nullptr;
    int olen = 0;
    caml_enter_blocking_section();
    const int ok = gpg_SignEncrypt(static_cast<int>(list.size()), list.data(), signer.c_str(),
                                   static_cast<int>(msg.size()), msg.data(), &out, &olen);
    caml_leave_blocking_section();
    CAMLreturn(outcome(ok, out, olen));
}
} // extern C

/*
 *   cpp_gpg_decrypt_verify : string -> string -> bool * string
 */
extern "C" {
value cpp_gpg_decrypt_verify(value vsigner, value vcipher)
{
    CAMLparam2(vsigner, vcipher);
    const std::string signer = copy_of(vsigner);
    const std::string cipher = copy_of(vcipher);
    char *out = nullptr;
    int olen = 0;
    caml_enter_blocking_section();
    const int ok = gpg_DecryptVerify(static_cast<int>(cipher.size()), cipher.data(), signer.c_str(),
                                     &out, &olen);
    caml_leave_blocking_section();
    CAMLreturn(outcome(ok, out, olen));
}
} // extern C

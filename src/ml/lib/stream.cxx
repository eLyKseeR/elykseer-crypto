extern "C" {
#include <caml/mlvalues.h>
#include <caml/memory.h>
#include <caml/alloc.h>
#include <caml/custom.h>
#include <caml/fail.h>
}

#include <cstdint>

struct CKey96 { void *ptr; };
struct CKey256 { void *ptr; };
struct CStreamCipher { void *ptr; };
struct _cpp_cstdio_buffer { char *_buf; long _len; };

extern "C" {
  CStreamCipher* mk_StreamCipher(int, CKey256*, CKey96*);
  void release_StreamCipher(CStreamCipher*);
  bool xor_at_StreamCipher(CStreamCipher*, unsigned long long,
                           const unsigned char*, unsigned char*, unsigned long);
}

#define CPP_PTR(v) (*((CStreamCipher**) Data_custom_val(v)))
#define CPP_BUFFER(v) (*((_cpp_cstdio_buffer**) Data_custom_val(v)))

static void finalize_stream(value v)
{
  CStreamCipher *p = CPP_PTR(v);
  if (p) release_StreamCipher(p);
}

static struct custom_operations stream_ops = {
  (char*)"elykseer.stream_cipher", finalize_stream,
  custom_compare_default, custom_hash_default,
  custom_serialize_default, custom_deserialize_default
};

extern "C" value cpp_create_stream_cipher(value vkind, value vk, value vnonce)
{
  CAMLparam3(vkind, vk, vnonce);
  CAMLlocal1(res);
  auto key = *((CKey256**)Data_custom_val(vk));
  auto nonce = *((CKey96**)Data_custom_val(vnonce));
  auto p = mk_StreamCipher(Int_val(vkind), key, nonce);
  if (!p) caml_failwith("Stream.create: invalid arguments or cipher initialization failed");
  res = caml_alloc_custom(&stream_ops, sizeof(CStreamCipher*), 1, 1000);
  CPP_PTR(res) = p;
  CAMLreturn(res);
}

extern "C" value cpp_xor_at_stream_cipher(value vc, value voffset, value vlen,
                                            value vin, value vout)
{
  CAMLparam5(vc, voffset, vlen, vin, vout);
  auto in = CPP_BUFFER(vin);
  auto out = CPP_BUFFER(vout);
  long len = Long_val(vlen);
  long offset = Long_val(voffset);
  if (len < 0 || offset < 0 || !in || !out || len > in->_len || len > out->_len)
    CAMLreturn(Val_false);
  CAMLreturn(Val_bool(xor_at_StreamCipher(CPP_PTR(vc),
      static_cast<unsigned long long>(offset),
      reinterpret_cast<unsigned char const*>(in->_buf),
      reinterpret_cast<unsigned char*>(out->_buf),
      static_cast<unsigned long>(len))));
}

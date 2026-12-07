(* Known answers for key "Jefe": RFC 2202 (MD5, SHA1), RFC 4231 (SHA256),
   NIST HMAC-SHA3 examples. Checks both the string and the buffer binding. *)
open Elykseer_crypto
module Buffer = Mlcpp_cstdio.Cstdio.File.Buffer

let key = "Jefe"
let msg = "what do ya want for nothing?"
let failed = ref false

let check name (module H : Hmac.HmacBase) expected =
  List.iter (fun (variant, actual) ->
      if actual <> expected then begin
        Printf.printf "FAIL %s.%s: got %s, expected %s\n" name variant actual expected;
        failed := true
      end)
    [ "string", H.string key msg;
      "buffer", H.buffer key (Buffer.from_string msg) ]

let () =
  check "Md5" (module Hmac.Md5) "750c783e6ab0b503eaa86e310a5db738";
  check "Sha1" (module Hmac.Sha1) "effcdf6ae5eb2fa2d27416d5f184df9c259a7c79";
  check "Sha256" (module Hmac.Sha256)
    "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843";
  check "Sha3_256" (module Hmac.Sha3_256)
    "c7d4072e788877ae3596bbb0da73b887c9171f93095b294ae857fbe2645e1ba5";
  if !failed then exit 1

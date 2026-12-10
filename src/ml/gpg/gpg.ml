external sign_encrypt_stub : string array -> string -> string -> bool * string = "cpp_gpg_sign_encrypt"
external decrypt_verify_stub : string -> string -> bool * string = "cpp_gpg_decrypt_verify"

let result (ok, s) = if ok then Ok s else Error s

(* a fingerprint with a zero byte would be cut off in C *)
let plain s = not (String.contains s '\000')

let sign_encrypt ~recipients ~signer msg =
  if List.for_all plain (signer :: recipients) then
    result (sign_encrypt_stub (Array.of_list recipients) signer msg)
  else Error "not a fingerprint"

let decrypt_verify ~signer cipher =
  if plain signer then result (decrypt_verify_stub signer cipher)
  else Error "not a fingerprint"

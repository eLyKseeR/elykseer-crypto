open Mlcpp_cstdio

type b = Cstdio.File.Buffer.ta
type kind = ChaCha20 | Aes256Ctr
type t

external create : int -> Key256.t -> Key96.t -> t = "cpp_create_stream_cipher"
external xor_at : t -> int -> int -> b -> b -> bool = "cpp_xor_at_stream_cipher"

let create kind key nonce =
  let kind = match kind with ChaCha20 -> 0 | Aes256Ctr -> 1 in
  create kind key nonce

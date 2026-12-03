type b = Mlcpp_cstdio.Cstdio.File.Buffer.ta

type kind = ChaCha20 | Aes256Ctr
type t

(* Create a stream cipher for one (key, nonce) pair. Reusing the pair for
   different messages is unsafe. The cipher object is not thread-safe. *)
val create : kind -> Key256.t -> Key96.t -> t

(* xor_at cipher offset len input output XORs len bytes beginning at offset
   into the keystream. Buffers must have at least len bytes; input and output
   may be the same buffer, but must not partially overlap. Returns false if
   the range is invalid or the underlying cipher reports an error. *)
val xor_at : t -> int -> int -> b -> b -> bool

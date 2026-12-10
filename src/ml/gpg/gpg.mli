(* OpenPGP through GnuPG (gpgme), with the keyring of GNUPGHOME and its agent.
   Keys are named by the full fingerprint of their primary key; names and e-mail
   addresses are not accepted.

   This is the library elykseer_crypto.gpg: only programs that use it need gpgme *)

(* [sign_encrypt ~recipients ~signer plain] is an armored message that every
   recipient can decrypt, signed with the secret key of [signer]. The result or
   the reason of the failure *)
val sign_encrypt : recipients:string list -> signer:string -> string -> (string, string) result

(* the content of a message, only if it carries a good signature of [signer].
   Signatures of revoked keys are rejected; a key that expired meanwhile is
   accepted, so that archived data stays readable *)
val decrypt_verify : signer:string -> string -> (string, string) result

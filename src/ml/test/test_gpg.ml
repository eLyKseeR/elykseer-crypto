(* elykseer_crypto.gpg with keys made for the test, in a GnuPG home of its own.
   Skipped if there is no gpg program *)

open Elykseer_crypto_gpg

let failures = ref 0
let check what ok =
  Printf.printf "  %s  %s\n%!" (if ok then "ok  " else "FAIL") what;
  if not ok then incr failures

(* short: the socket of gpg-agent lies in it, and its path is limited *)
let temp_home () =
  let d = Printf.sprintf "/tmp/lxrgpg%d-%d" (Unix.getpid ()) (Random.bits () land 0xffff) in
  Unix.mkdir d 0o700; d

let use home = Unix.putenv "GNUPGHOME" home

let sh fmt =
  Printf.ksprintf (fun cmd ->
      if Sys.command ("( " ^ cmd ^ " ) > /dev/null 2>&1") <> 0 then failwith ("command failed: " ^ cmd)) fmt

let output fmt =
  Printf.ksprintf (fun cmd ->
      let ic = Unix.open_process_in cmd in
      let s = In_channel.input_all ic in
      ignore (Unix.close_process_in ic); String.trim s) fmt

let gpg = "gpg --batch --pinentry-mode loopback --passphrase ''"

let fingerprint name =
  output "gpg --batch --with-colons --list-keys '=%s' 2> /dev/null | awk -F: '$1==\"fpr\"{print $10; exit}'" name

let new_key ?(options = "") ?(expires = "never") name =
  sh "%s %s --quick-gen-key %s default default %s" gpg options name expires;
  fingerprint name

let write file s = Out_channel.with_open_bin file (fun oc -> output_string oc s)
let read file = In_channel.with_open_bin file In_channel.input_all

let run dir =
  Random.self_init ();
  let home = temp_home () and other = temp_home () in
  use home;
  Fun.protect ~finally:(fun () ->
      List.iter (fun h ->
          ignore (Sys.command ("GNUPGHOME=" ^ h ^ " gpgconf --kill all > /dev/null 2>&1"));
          ignore (Sys.command ("rm -rf " ^ h))) [ home; other ])
  @@ fun () ->
  let writer = new_key "writer" and reader = new_key "reader"
  and recovery = new_key "recovery" and stranger = new_key "stranger" in
  let secret = "key material \000 with zero bytes \255\n" ^ String.make 5000 'x' in
  let ok = function Ok s -> s = secret | Error _ -> false in
  let refused = function Ok _ -> false | Error why -> why <> "" in

  let message = match Gpg.sign_encrypt ~recipients:[ reader; recovery ] ~signer:writer secret with
    | Ok m -> m
    | Error why -> failwith ("sign_encrypt: " ^ why) in
  check "an armored message" (String.starts_with ~prefix:"-----BEGIN PGP MESSAGE-----" message);
  check "decrypted and verified, zero bytes and all" (ok (Gpg.decrypt_verify ~signer:writer message));
  check "fingerprint in lower case" (ok (Gpg.decrypt_verify ~signer:(String.lowercase_ascii writer) message));
  check "another signer is expected" (refused (Gpg.decrypt_verify ~signer:stranger message));
  check "the signer by name is not accepted" (refused (Gpg.decrypt_verify ~signer:"writer" message));
  let damaged = Bytes.of_string message in
  let i = Bytes.length damaged / 2 in
  Bytes.set damaged i (if Bytes.get damaged i = 'A' then 'B' else 'A');
  check "a damaged message" (refused (Gpg.decrypt_verify ~signer:writer (Bytes.to_string damaged)));
  check "no message at all" (refused (Gpg.decrypt_verify ~signer:writer "nonsense"));

  check "no recipient" (refused (Gpg.sign_encrypt ~recipients:[] ~signer:writer secret));
  check "unknown recipient"
    (refused (Gpg.sign_encrypt ~recipients:[ reader; String.make 40 'A' ] ~signer:writer secret));
  check "recipient by name" (refused (Gpg.sign_encrypt ~recipients:[ "reader" ] ~signer:writer secret));
  check "unknown signer" (refused (Gpg.sign_encrypt ~recipients:[ reader ] ~signer:(String.make 40 'B') secret));

  (* messages that did not come from the writer *)
  let file name = Filename.concat dir name in
  write (file "plain") secret;
  let made name options =
    sh "%s --yes --trust-model always %s -o %s %s" gpg options (file name) (file "plain");
    read (file name) in
  check "encrypted but not signed"
    (refused (Gpg.decrypt_verify ~signer:writer (made "unsigned" ("--encrypt -r " ^ reader))));
  check "signed by someone else"
    (refused (Gpg.decrypt_verify ~signer:writer
                (made "foreign" (Printf.sprintf "--sign --encrypt -u %s -r %s" stranger reader))));

  (* only the recipients: an "encrypt-to" of the configuration is not followed *)
  write (Filename.concat home "gpg.conf") ("encrypt-to " ^ stranger ^ "\n");
  let recipients_of file =
    output "gpg --batch --list-packets %s 2> /dev/null | grep -c '^:pubkey enc packet'" (Filename.quote file) in
  ignore (made "configured" ("--encrypt -r " ^ reader));
  check "the gpg program adds the configured one" (recipients_of (file "configured") = "2");
  let narrow = Result.get_ok (Gpg.sign_encrypt ~recipients:[ reader ] ~signer:writer secret) in
  write (file "narrow") narrow;
  check "sign_encrypt does not" (recipients_of (file "narrow") = "1");
  Sys.remove (Filename.concat home "gpg.conf");

  (* a second place with only the recovery key and the public key of the writer *)
  sh "%s --export-secret-keys %s > %s" gpg recovery (file "recovery.sec");
  sh "%s --export %s %s > %s" gpg writer recovery (file "public");
  use other;
  sh "%s --import %s %s" gpg (file "public") (file "recovery.sec");
  check "each recipient can read" (ok (Gpg.decrypt_verify ~signer:writer message));
  check "not without a secret key of a recipient" (refused (Gpg.decrypt_verify ~signer:writer narrow));
  use home;

  (* a key that expired long ago, with a signature of its time *)
  let past = "--faked-system-time 20200101T000000" in
  let old = new_key ~options:past ~expires:"1d" "old" in
  let old_reader = new_key ~options:past "old-reader" in
  let message_old = made "old" (Printf.sprintf "%s --sign --encrypt -u %s -r %s" past old old_reader) in
  check "the key of the signer expired since" (ok (Gpg.decrypt_verify ~signer:old message_old));

  (* revoke the writer with the certificate GnuPG made together with the key *)
  let cert = Printf.sprintf "%s/openpgp-revocs.d/%s.rev" home writer in
  sh "sed 's/^:---/---/' %s > %s" cert (file "revoke");
  sh "%s --import %s" gpg (file "revoke");
  check "a revoked signer" (refused (Gpg.decrypt_verify ~signer:writer message))

let () =
  if Sys.command "command -v gpg > /dev/null 2>&1 && command -v gpgconf > /dev/null 2>&1" <> 0 then
    print_endline "skip: elykseer_crypto.gpg needs the gpg program"
  else begin
    let dir = Filename.temp_dir "lxr_test_gpg" "" in
    Fun.protect ~finally:(fun () -> ignore (Sys.command ("rm -rf " ^ Filename.quote dir)))
      (fun () -> run dir);
    if !failures > 0 then (Printf.printf "%d gpg test(s) failed\n" !failures; exit 1)
    else print_endline "all gpg tests passed"
  end

open Elykseer_crypto
open Mlcpp_cstdio
open Mlcpp_filesystem

(* Demonstration values only. Never reuse a key/nonce pair for different data. *)
let key = Key256.from_hex "1234567890123456789012345678901234567890123456789012345678901234"
let nonce = Key96.from_hex "123456789012345678901234"

let read_file fn =
  Cstdio.File.fopen fn "r" |> function
  | Ok fptr -> begin
      let sz = Filesystem.Path.file_size (Filesystem.Path.from_string fn) in
      let buf = Cstdio.File.Buffer.create sz in
      Cstdio.File.fread buf sz fptr |> function
      | Ok cnt -> Cstdio.File.fclose fptr |> ignore; Ok (cnt, buf)
      | Error (errno, errstr) ->
          Cstdio.File.fclose fptr |> ignore;
          Printf.printf "no:%d err:%s\n" errno errstr;
          Error (-98)
    end
  | Error _ -> Error (-99)

let write_file sz buf fn =
  Cstdio.File.fopen fn "w" |> function
  | Ok fptr -> begin
      let sz' = min sz (Cstdio.File.Buffer.size buf) in
      Cstdio.File.fwrite buf sz' fptr |> function
      | Ok cnt -> Cstdio.File.fclose fptr |> ignore; Ok cnt
      | Error (errno, errstr) ->
          Cstdio.File.fclose fptr |> ignore;
          Printf.printf "no:%d err:%s\n" errno errstr;
          Error (-96)
    end
  | Error _ -> Error (-97)

let fail msg = prerr_endline msg; exit 1

let () =
  Global.initialize () |> ignore;
  (match read_file "./test.txt" with
   | Error code -> fail (Printf.sprintf "Could not read test.txt (%d)" code)
   | Ok (len, input) ->
       let encrypted = Cstdio.File.Buffer.create len in
       let cipher = Stream.create Stream.ChaCha20 key nonce in
       if not (Stream.xor_at cipher 0 len input encrypted) then
         fail "Stream encryption failed";
       (match write_file len encrypted "./test.stream" with
        | Ok _ -> ()
        | Error code -> fail (Printf.sprintf "Could not write test.stream (%d)" code));
       let decrypted = Cstdio.File.Buffer.create len in
       let cipher = Stream.create Stream.ChaCha20 key nonce in
       if not (Stream.xor_at cipher 0 len encrypted decrypted) then
         fail "Stream decryption failed";
       (match write_file len decrypted "./test.plain.stream" with
        | Ok _ -> ()
        | Error code -> fail (Printf.sprintf "Could not write test.plain.stream (%d)" code)));
  Global.cleanup () |> ignore

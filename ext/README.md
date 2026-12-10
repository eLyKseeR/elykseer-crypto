External Dependencies
=====================

the content of the 'ext/' directory:

  sizebounded/


sizebounded
===========

license: BSD3

https://github.com/CodiePP/sizebounded.git


GPGme
=====

license: GNU Lesser General Public License (LGPL)
         or the GNU General Public License (GPL)

https://dev.gnupg.org/source/gpgme.git


and its dependencies:

export CPPFLAGS="-I$(pwd)/../win64/include"
export LDFLAGS="-L$(pwd)/../win64/lib"

libgpg-error
	./configure --disable-static --enable-shared --disable-doc --prefix=$(pwd)/../win64 --enable-install-gpg-error-config
libassuan
	./configure --disable-static --enable-shared --disable-doc --prefix=$(pwd)/../win64
gpgme
	./configure --disable-static --enable-shared --disable-gpgsm-test --disable-g13-test --disable-gpg-test --disable-gpgconf-test --with-libassuan-prefix=$(pwd)/../win64  --with-libgpg-error-prefix=$(pwd)/../win64  --prefix=$(pwd)/../win64

The three are built as shared libraries (LGPL). Programs that use them find them in
`ext/<system>_<machine>/lib`; install them with the program for use elsewhere. The OCaml
library `elykseer_crypto.gpg` finds gpgme with pkg-config:

	export PKG_CONFIG_PATH=$(pwd)/<system>_<machine>/lib/pkgconfig


(from https://gnupg.org/ftp/gcrypt/)


## cross compilation

### Windows

Compile project using platform file:

1. mkdir -p dist; cd build

2. cmake --fresh -DCMAKE_TOOLCHAIN_FILE=../support/Toolchain_Darwin_to_Windows.cmake --install-prefix=$(pwd)/../dist -DCMAKE_BUILD_TYPE=Release -GNinja ..

3. make && make install/strip


### dependencies

Prepare dependencies in "ext":

1. cd ext

2. download a zip and extract here: https://github.com/skeeto/w64devkit/releases

3. set environment variables CC, CXX, AR, RANLIB to point to "x86_64-w64-mingw32-gcc"

4. run `make xWin64`



#### zlib: https://zlib.net/zlib-1.3.tar.xz

   2.1 mkdir build; cd build

   2.2 cmake --fresh -DCMAKE_TOOLCHAIN_FILE=../../../support/Toolchain_Darwin_to_Windows.cmake --install-prefix=$(pwd)/../../xWindows_x86_64 -DCMAKE_BUILD_TYPE=Release ..

   2.3 make & make install


#### OpenSSL

export AR=/opt/llvm-mingw/bin/x86_64-w64-mingw32-ar
export AS=/opt/llvm-mingw/bin/x86_64-w64-mingw32-as
export CC=/opt/llvm-mingw/bin/x86_64-w64-mingw32-clang
export CXX=/opt/llvm-mingw/bin/x86_64-w64-mingw32-clang++
export RANLIB=/opt/llvm-mingw/bin/x86_64-w64-mingw32-ranlib
export OBJCOPY=/opt/llvm-mingw/bin/x86_64-w64-mingw32-objcopy
export RC=/opt/llvm-mingw/bin/x86_64-w64-mingw32-windres

source: https://github.com/openssl/openssl
`./Configure mingw64 --prefix=$(pwd)/../xWindows_x86_64 --openssldir=$(pwd)/../xWindows_x86_64`

- link with these libraries:
    -lssl -lcrypto -lws2_32 -lgdi32 -lcrypt32



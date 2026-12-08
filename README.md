# The Poseidon Server Framework

<img src="poseidon_4000x3200.svg" height="135">

1. Coroutines (fibers)
2. Native TCP, TLS over TCP and UDP over either IPv4 or IPv6
3. I/O multiplexing basing on epoll
4. HTTP and WebSocket with permessage-deflate
5. Configurable modules
6. Asynchronous MySQL, MongoDB and Redis access

# How to build

#### Install dependencies

```sh
# For Debian, Ubuntu, Linux Mint
sudo apt-get install -y --no-install-recommends g++ meson ninja-build  \
      python3 python3-pip pkgconf zlib1g-dev  \
      lib{unwind,zstd,tirpc,sasl2,ldap,lz4,curl4-openssl,edit,pcre2,fido2}-dev
```

#### Build and install dependencies

```sh
git submodule update --init

(cd asteria &&
 ./makedeb.sh
 && sudo dpkg -i *.deb)

(cd dep &&
 ./makedeb_hiredis.sh &&
 ./makedeb_llhttp.sh &&
 ./makedeb_mongo-c-driver.sh &&
 ./makedeb_mysql-client.sh &&
 sudo dpkg -i *.deb)
```

#### Build and run Poseidon

```sh
meson setup -Ddebug=true -Denable-debug-checks=true build_debug
cd build_debug
ninja
ninja run   # Press Ctrl-C to quit.
```

# License

BSD 3-Clause License

# IRC channel:

<ircs://irc.libera.chat:6697/#mcfproj>

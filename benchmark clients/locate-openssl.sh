#!/bin/sh

UNAME_S=$(uname -s 2>/dev/null || echo Unknown)
if [ "$UNAME_S" != "Darwin" ]; then
    # Not macOS, no special handling needed
    exit 0
fi

FOUND_LIB=""
# Include Homebrew, MacPorts, and Conda locations
CANDIDATES="\
    /opt/homebrew/opt/openssl@1.1/lib \
    /opt/homebrew/Cellar/openssl@1.1/*/lib \
    /usr/local/opt/openssl@1.1/lib \
    /opt/local/lib \
    ${CONDA_PREFIX:+$CONDA_PREFIX/lib} \
"
for d in $CANDIDATES
do
    for cand in "$d"; do
        if [ -e "$cand/libcrypto.1.1.dylib" ]; then
            FOUND_LIB="$cand"
            break
        fi
    done
    [ -n "$FOUND_LIB" ] && break
done

if [ -n "$FOUND_LIB" ]; then
    echo "$FOUND_LIB"
    exit 0
else
    echo "[ERROR] OpenSSL 1.1 not found (libcrypto.1.1.dylib)." 1>&2
    echo "The prebuilt macOS client depends on OpenSSL 1.1, which is no longer shipped by Homebrew." 1>&2
    echo "Options:" 1>&2
    echo "  1) MacPorts: install openssl11 and re-run:" 1>&2
    echo "     sudo port install openssl11    # library in /opt/local/lib" 1>&2
    echo "  2) Conda (if you use it): create an env with openssl=1.1 and run this script from that shell." 1>&2
    echo "     conda create -n ossl11 -y openssl=1.1 ; conda activate ossl11" 1>&2
    echo "  3) Run inside the provided Linux VM (Vagrant) where dependencies are preinstalled." 1>&2
    echo "     See assignment/common/*/Vagrantfile and run the client there." 1>&2
    exit 1
fi
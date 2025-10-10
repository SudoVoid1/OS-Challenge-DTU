#!/bin/sh
#
# This is the configuration of the milestone test run.
#

# path is the current folder
PATHTOCOMMON=../common
SERVER=localhost
PORT=5003
SEED=3435245
TOTAL=100
START=0
DIFFICULTY=30000000
REP_PROB_PERCENT=20
DELAY_US=600000
PRIO_LAMBDA=1.5

# Resolve client binary path
CLIENT_BIN="$PATHTOCOMMON/$(./get-bin-path.sh)/client"

# On macOS, the prebuilt client depends on OpenSSL 1.1 (libcrypto.1.1.dylib).
# Try to locate it and set DYLD_FALLBACK_LIBRARY_PATH so the loader can find it.
UNAME_S=$(uname -s 2>/dev/null || echo Unknown)
if [ "$UNAME_S" = "Darwin" ]; then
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
		# Prepend to fallback search path so dyld can find libcrypto.1.1.dylib
		if [ -n "$DYLD_FALLBACK_LIBRARY_PATH" ]; then
			export DYLD_FALLBACK_LIBRARY_PATH="$FOUND_LIB:$DYLD_FALLBACK_LIBRARY_PATH"
		else
			export DYLD_FALLBACK_LIBRARY_PATH="$FOUND_LIB"
		fi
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
fi

"$CLIENT_BIN" "$SERVER" "$PORT" "$SEED" "$TOTAL" "$START" "$DIFFICULTY" "$REP_PROB_PERCENT" "$DELAY_US" "$PRIO_LAMBDA"

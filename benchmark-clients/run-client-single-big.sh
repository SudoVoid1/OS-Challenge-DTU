#!/bin/sh
#
# Send 1 very big request of difficulty 30 000 000

# path is the current folder
PATHTOCOMMON=../common
SERVER=localhost
PORT=5003
SEED=3435245
TOTAL=1
START=0
DIFFICULTY=30000000
REP_PROB_PERCENT=20
DELAY_US=6000 # doesn't matter for a single request
PRIO_LAMBDA=1.5

# Resolve client binary path
CLIENT_BIN="$PATHTOCOMMON/$(./get-bin-path.sh)/client"

# On macOS, locate OpenSSL 1.1 and set DYLD_FALLBACK_LIBRARY_PATH
OPENSSL_LIB=$(./locate-openssl.sh) || exit 1
if [ -n "$OPENSSL_LIB" ]; then
	if [ -n "$DYLD_FALLBACK_LIBRARY_PATH" ]; then
		export DYLD_FALLBACK_LIBRARY_PATH="$OPENSSL_LIB:$DYLD_FALLBACK_LIBRARY_PATH"
	else
		export DYLD_FALLBACK_LIBRARY_PATH="$OPENSSL_LIB"
	fi
fi

"$CLIENT_BIN" "$SERVER" "$PORT" "$SEED" "$TOTAL" "$START" "$DIFFICULTY" "$REP_PROB_PERCENT" "$DELAY_US" "$PRIO_LAMBDA"

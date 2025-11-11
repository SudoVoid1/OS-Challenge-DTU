#!/bin/sh
#
# Send 50 requests of difficulty 3 000 000
# with a very short delay (0.06s)

# path is the current folder
PATHTOCOMMON=../common
SERVER=192.168.101.10 # server vm
PORT=5003
SEED=3435245
TOTAL=50
START=0
DIFFICULTY=3000000
REP_PROB_PERCENT=20
DELAY_US=6000 # 6000 us = 6 ms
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

#!/bin/sh
#
# This is the configuration of the final run.
# The seed value will be a non-zero value that will not be disclosed.
#

PATHTOCOMMON=/home/vagrant/os-challenge-common
SERVER=192.168.101.10
PORT=5003
SEED=5041
TOTAL=250
START=0
DIFFICULTY=30000000
REP_PROB_PERCENT=0
DELAY_US=1500000 # 1.5 seconds
PRIO_LAMBDA=1.5

$PATHTOCOMMON/$(./get-bin-path.sh)/client $SERVER $PORT $SEED $TOTAL $START $DIFFICULTY $REP_PROB_PERCENT $DELAY_US $PRIO_LAMBDA

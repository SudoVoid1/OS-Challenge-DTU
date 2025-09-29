#!/bin/bash

declare -A servers
servers["reference"]="bash ../common/run-reference-server"
servers["current"]="../server 5003"
servers["experiment"]="../experiment/exp-thread/server"

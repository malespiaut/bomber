#!/bin/sh
# Four programs play one match, over a bad line. In the end all have the same.
# Usage: tests/net_processes.sh NET_NODE
set -eu

node=$1
folder=$(mktemp -d)
trap 'kill $(jobs -p) 2>/dev/null || true; rm -rf "$folder"' EXIT

"$node" host "$folder/port" 20 >"$folder/host" & host=$!
tries=0
while [ ! -s "$folder/port" ]; do
	sleep 0.1
	tries=$((tries+1))
	[ $tries -lt 100 ]
done
port=$(cat "$folder/port")
"$node" join "$port" a >"$folder/a" & a=$!
"$node" join "$port" b >"$folder/b" & b=$!
sleep 7 # He comes during the match
"$node" join "$port" c >"$folder/c" & c=$!
for program in $host $a $b $c; do
	wait $program
done
for name in a b c; do
	diff "$folder/host" "$folder/$name"
done

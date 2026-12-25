#!/bin/sh
# stock-over.sh -- make a complete stock module linkable under source objects that replace parts of it
#
# Usage: scripts/stock-over.sh <nm> <objcopy> <stock.ko> <out.o> <source.o>...
set -e

[ $# -ge 5 ] || { sed -n '4p' "$0" >&2; exit 1; }
NM=$1 OBJCOPY=$2 IN=$3 OUT=$4
shift 4
here=$(dirname "$0")

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mod=$(basename "$IN" .ko)
sh "$here/ko2obj.sh" "$OBJCOPY" stock "$IN" "$tmp/a.o"
"$OBJCOPY" --redefine-sym "_stock_${mod}_init=init_module" \
	--redefine-sym "_stock_${mod}_exit=cleanup_module" "$tmp/a.o" "$tmp/b.o"
sh "$here/weaken.sh" "$NM" "$OBJCOPY" "$tmp/b.o" "$OUT" "$@"

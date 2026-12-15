#!/usr/bin/env sh
# genbin2s.sh <input.bin> <output.s> <symbol_name>
# Replacement for bin2s when the tool is missing from PATH

IN="$1"
OUT="$2"
SYM="$3"

if [ ! -f "$IN" ]; then
    echo "genbin2s: input not found: $IN" >&2
    exit 1
fi

SIZE=$(wc -c < "$IN" | tr -d ' ')

{
    echo "\t.globl ${SYM}"
    echo "\t.globl size_${SYM}"
    echo ""
    echo "\t.data"
    echo "\t.align 4"
    echo ""
    echo "${SYM}:"
    # Emit bytes as .byte directives, 16 per line
    od -An -tx1 -v "$IN" | tr -s ' ' '\n' | grep -v '^$' | \
    awk 'BEGIN{n=0} {
        if (n==0) printf "\t.byte 0x%s", $1
        else printf ", 0x%s", $1
        n++
        if (n==16) { printf "\n"; n=0 }
    }
    END { if (n!=0) printf "\n" }'
    echo ""
    echo "\t.align 4"
    echo "size_${SYM}:"
    echo "\t.word ${SIZE}"
} > "$OUT"

echo "genbin2s: $IN -> $OUT (${SIZE} bytes, symbol ${SYM})"

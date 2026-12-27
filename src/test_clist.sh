#!/bin/sh
# Check the public listing and that CLIST leaves the compiled image intact.
set -eu
cli=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
work=$(mktemp -d "${TMPDIR:-/tmp}/opencomal-clist.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
cp ../samples/tests/recurse.lst "$work"
(
    cd "$work"
    HOME="$PWD" "$cli" >listing <<'EOF'
enter "recurse.lst"
compile
csave "before.ocb"
clist
csave "after.ocb"
quit
y
EOF
    cmp before.ocb after.ocb
    while IFS= read -r expected; do
        if ! grep -Fq "$expected" listing; then
            echo "Missing CLIST output: $expected" >&2
            cat listing >&2
            exit 1
        fi
    done <<'EOF'
Format OCB1 v1.6 flags=0x00000000 header=48 sections=9 entry=0:0
CODE     kind=6
ROUTINES (3)
FUNC fact#(n#) pc=[
PUSH_CONST op=0x10 arity=1
const[0]=INT 10
RESOLVE    op=0x8c arity=3
fact# target=2 argc=1
ARG        op=0x8d arity=2
CALL       op=0x80 arity=0
RET_VALUE  op=0x82 arity=0
EOF
)

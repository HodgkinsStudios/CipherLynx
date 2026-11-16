#!/usr/bin/env bash
set -euo pipefail
if (( $# != 1 )); then echo "Usage: $0 archive.zip" >&2; exit 1; fi
archive=$1
if (( $(stat -c%s "$archive") <= 50000000 )); then echo "No split needed: $archive"; exit 0; fi
split --bytes=50000000 --numeric-suffixes=1 --suffix-length=3 "$archive" "${archive}.part"
printf 'Reassemble with: cat %s.part* > %s\n' "$archive" "$archive"

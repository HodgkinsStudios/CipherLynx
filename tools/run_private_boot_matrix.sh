#!/usr/bin/env bash
# Private BIOS/game audit runner. This script ships WITHOUT firmware/cartridge data.
set -euo pipefail
if (( $# < 2 ));then
    echo "Usage: $0 /path/to/lynxboot.img /path/to/private/rom-directory [steps=25000000] [diagnostic-program]" >&2
    exit 2
fi
bios=$1;dir=$2;steps=${3:-25000000};exe=${4:-./build/developer/cipherlynx_boot_diagnostic}
[[ -f "$bios" && -d "$dir" ]] || { echo 'BIOS or ROM directory missing' >&2;exit 2; }
[[ -x "$exe" ]] || { echo 'Diagnostic executable missing' >&2;exit 2; }
printf 'cartridge\tsteps\tstalled\tcartridge_strobes\tlcd_batches\tsprite_jobs\tcolours\tfallback_opcodes\tunique_recent_pcs\tpc\n'
shopt -s nullglob
for file in "$dir"/*.lnx "$dir"/*.lyx;do
    out=$("$exe" "$bios" "$file" "$steps") || continue
    filename=$(basename "$file")
    printf '%s\n' "$out" | awk -v name="$filename" -v st="$steps" '
        /steps=/ {for(i=1;i<=NF;i++){split($i,a,"="); if(a[1]=="stalled") stalled=a[2]; if(a[1]=="cart_strobes") strobes=a[2]}}
        /Unique PCs/ {n=$NF}
        /LCD completed_batches/ {for(i=1;i<=NF;i++){split($i,a,"="); if(a[1]=="completed_batches")frames=a[2];if(a[1]=="sprite_jobs")jobs=a[2];if(a[1]=="distinct_screen_colors")colors=a[2]}}
        /CPU pc=/ {for(i=1;i<=NF;i++){split($i,a,"=");if(a[1]=="pc")pc=a[2];if(a[1]=="fallback_opcodes")fallback=a[2]}}
        END{printf "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n",name,st,stalled,strobes,frames,jobs,colors,fallback,n,pc}'
done

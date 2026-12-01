#!/bin/bash
# Step 1: write dataList.txt for a run from its raw files.
# usage: ./step1_make_datalist.sh RUN_DIR
# RUN_DIR holds one folder per CoBo, cobo00 ... cobo11, each with that CoBo's raw files of the run:
#   RUN_DIR/cobo00/29Jun2024-111555-run-1240-00.evt, ...-01.evt, ...
# dataList.txt lists them with absolute paths, CoBo by CoBo, and within a CoBo by file number.
# The decoder starts a new CoBo at every file ending with "00.evt", so each CoBo must have its -00.evt file.
set -euo pipefail
if [ $# -ne 1 ] || [ ! -d "$1" ]; then echo "usage: $0 RUN_DIR   (RUN_DIR holds cobo00 ... cobo11 with the raw .evt files)"; exit 1; fi
dir=$(cd "$1" && pwd)
out=$dir/dataList.txt
: > "$out"
for cobo in "$dir"/cobo[0-9][0-9]; do
  files=$(ls "$cobo"/*.evt 2>/dev/null | sort) || true
  if [ -z "$files" ]; then echo "no .evt file in $cobo"; exit 1; fi
  case "$(echo "$files" | head -1)" in *00.evt) ;; *) echo "$cobo has no file ending with 00.evt"; exit 1 ;; esac
  echo "$files" >> "$out"
done
echo "wrote $out: $(wc -l < "$out" | tr -d ' ') files in $(ls -d "$dir"/cobo[0-9][0-9] | wc -l | tr -d ' ') CoBo"

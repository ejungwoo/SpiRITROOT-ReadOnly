# Examples

Run everything in this folder. Once:

```bash
cd $REPO/examples && cp ../build/rootlogon.C .rootlogon.C   # REPO: where you built the library
SPIRIT_DATA=~/data/spirit                                   # your data folder
RAW_DIR=$SPIRIT_DATA/raw                                    # holds run_1240/cobo00 ... cobo11/*.evt
RUN_DIR=$RAW_DIR/run_1240
GG_FILE=$SPIRIT_DATA/ggNoise/ggNoise1238.root
RECO_FILE=$SPIRIT_DATA/run1240_s00.reco.preview.root
```

| step | command | arguments | output |
|---|---|---|---|
| 1 | `./step1_make_datalist.sh $RUN_DIR` | run folder | `$RUN_DIR/dataList.txt` |
| 2 | `root -l -b -q "step2_generate_metadata.C(1240, \"$RUN_DIR/dataList.txt\", \"$RAW_DIR\")"` | run, file list, folder above the run folder | `$RUN_DIR/metadata/`, `metadataList.txt` (replaces existing ones; skip if present) |
| 3 | `root -l -b -q "step3_gg_noise_run.C(1240, \"$SPIRIT_DATA/ggNoise\")"` | run, local GG folder (optional) | GG noise run, its file on HOKUSAI, and whether the local file exists |
| 4 | `root -l "step4_quick_viewer.C(\"$RUN_DIR\", \"$GG_FILE\")"` | run folder, GG file (`""` for none) | one window: pad plane (top view), side view (z vs time bucket), waveforms of a clicked pad; Next/Prev |
| 5 | `root -l -b -q "step5_read_raw.C(\"$RUN_DIR\", \"$GG_FILE\", 5, \"$SPIRIT_DATA/raw_pads.root\")"` | run folder, GG file, events, output | `raw_pads.root`: tree `pads` (maximum ADC per pad), TH2D `sumMaxADC` |
| 6 | `root -l "step6_read_reco.C(\"$RECO_FILE\", 2)"` | reconstruction file, entry | cluster and helix counts, clusters of the entry |
| 7 | `root -l "step7_draw_event.C(\"$RECO_FILE\", 2)"` | reconstruction file, entry | event display (top and side views); `next()`, `ev(N)` |

A macro started without arguments prints its usage. `unknown type name 'STCore'` means there is no `.rootlogon.C` in this folder; other errors are in the main [README](../README.md#quick-start). Each file's header comment explains more.

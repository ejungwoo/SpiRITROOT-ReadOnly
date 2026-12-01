# Examples

Run everything in the folder that holds the run folder (`run_1240/cobo00 ... cobo11/*.evt`), after copying the logon there:

```bash
REPO=~/Research/SpiRITROOT-ReadOnly; E=$REPO/examples   # where you built it
cd ~/data/spirit/raw && cp $REPO/build/rootlogon.C .rootlogon.C
```

| step | command | arguments | output |
|---|---|---|---|
| 1 | `$E/step1_make_datalist.sh run_1240` | run folder | `run_1240/dataList.txt` |
| 2 | `root -l -b -q "$E/step2_generate_metadata.C(1240, \"run_1240/dataList.txt\", \".\")"` | run, file list, folder above the run folder | `run_1240/metadata/`, `metadataList.txt` (replaces existing ones; skip if present) |
| 3 | `root -l -b -q "$E/step3_gg_noise_run.C(1240)"` | run | GG noise run and its file on HOKUSAI |
| 4 | `root -l "$E/step4_quick_viewer.C(\"run_1240\", \"../ggNoise/ggNoise1238.root\")"` | run folder, GG file (`""` for none) | pad plane viewer: Next/Prev, click a pad for its waveform |
| 5 | `root -l -b -q "$E/step5_read_raw.C(\"run_1240\", \"../ggNoise/ggNoise1238.root\", 5, \"raw_pads.root\")"` | run folder, GG file, events, output | `raw_pads.root`: tree `pads` (maximum ADC per pad), TH2D `sumMaxADC` |
| 6 | `root -l "$E/step6_read_reco.C(\"run1240_s00.reco.root\", 2)"` | reconstruction file, entry | cluster and helix counts, clusters of the entry |
| 7 | `root -l "$E/step7_draw_event.C(\"run1240_s00.reco.root\", 2)"` | reconstruction file, entry | event display (top and side views); `next()`, `ev(N)` |

A macro started without arguments prints its usage. `unknown type name 'STCore'` means there is no `.rootlogon.C` where ROOT started; other errors are in the main [README](../README.md#quick-start). Each file's header comment explains more.

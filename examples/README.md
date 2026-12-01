# Examples: from raw files to an event display

These steps take you from the raw files of one 2024 run to looking at its events and reading them in your own code. Each step is one macro or script in this folder.

## Quick start

Run everything from the folder that holds the run folder (`run_1240/` with `cobo00` ... `cobo11`), not from this `examples/` folder. ROOT loads the library only through `.rootlogon.C` in the folder where it starts.

```bash
REPO=~/Research/SpiRITROOT-ReadOnly          # where you cloned and built it (main README)
E=$REPO/examples
cd ~/data/spirit/raw                         # holds run_1240/
cp $REPO/build/rootlogon.C .rootlogon.C
$E/step1_make_datalist.sh run_1240
root -l -b -q "$E/step2_generate_metadata.C(1240, \"run_1240/dataList.txt\", \".\")"   # skip if run_1240 has metadata/ already
root -l "$E/step4_quick_viewer.C(\"run_1240\", \"../ggNoise/ggNoise1238.root\")"
```

- `unknown type name 'STCore'`: no `.rootlogon.C` where ROOT started. Copy it there (the `cp` line).
- A macro prints `usage: ...`: it needs arguments. Write them inside the quotes, as above.
- `no run_1240/dataList.txt`: ROOT started in another folder. Relative paths start from where ROOT started.

More errors and their fixes are in the main [README](../README.md#quick-start). The steps below explain each command.

The commands were run on the first 100 MB of each CoBo of run 1240 (2024, 124Xe, anodes 12–14 at 960 V). The pictures come from those runs.

## Step 1. Put the raw files in place and list them

A 2024 run has 12 CoBo. Each CoBo writes its own series of files, `...-run-1240-00.evt`, `-01.evt`, ... Put them in one folder per CoBo:

```
run_1240/cobo00/29Jun2024-111555-run-1240-00.evt
run_1240/cobo01/29Jun2024-111555-run-1240-00.evt
...
run_1240/cobo11/29Jun2024-111555-run-1240-00.evt
```

You can copy only the first part of each file (for example `head -c 100M`); the decoder stops at the last complete event.

Then write the list the decoder reads:

```bash
$E/step1_make_datalist.sh run_1240
```

This writes `run_1240/dataList.txt`: absolute paths, CoBo by CoBo. Every CoBo must have its `-00.evt` file, because that is where the decoder starts the next CoBo.

## Step 2. Make the meta data

The meta data tell the decoder where each event is in each CoBo's files. Make them from the raw files instead of downloading them:

```bash
root -l -b -q "$E/step2_generate_metadata.C(1240, \"run_1240/dataList.txt\", \".\")"
```

This writes `run_1240/metadata/*.meta.C<i>.root` and `run_1240/metadataList.txt`. For 12 × 100 MB it takes a few seconds. The result was checked against the meta data on HOKUSAI: all 712 frames of each CoBo agree in every field.

## Step 3. Pick the gating grid noise file

Switching the gating grid induces a noise pattern on the pads. It is measured in dedicated runs and subtracted pad by pad. `parameters/ggNoiseRuns.txt` tells which GG run belongs to a run:

```bash
root -l -b -q "$E/step3_gg_noise_run.C(1240)"
```

```
run 1240 (2024_124Xe): GG noise run 1238
  file on HOKUSAI: /data/RB230064/common_2024/ggNoise/ggNoise1238.root
```

Copy that file (about 50 MB) next to your data. You can also go on without it: pass `""` in steps 4 and 5, and the noise is not subtracted.

## Step 4. Look at events: quick viewer

```bash
root -l "$E/step4_quick_viewer.C(\"run_1240\", \"ggNoise1238.root\")"
```

The top panel is the pad plane seen from above (z along the beam, x across), with the largest ADC of each pad. Use the Next and Prev buttons, or type `next()`, `prev()` or `next(N)` for event N.

Click a pad to see its waveform below: on the left the raw ADC (the baseline is near 3900 and the signal goes down), on the right the ADC after the pedestal and the GG noise are subtracted.

![quick viewer](images/step4_click.png)

In run 1240 the pads beyond z ≈ 1090 mm are empty. Those layers ran at low voltage, so their signals are below threshold in this picture. `set_gain(91, 10)` multiplies layers 91 and above by 10 in the pad plane; `set_gain(91, 1)` undoes it.

`step4_quick_viewer.C("run_1240", "ggNoise1238.root", "", false)` uses the library's `STPlot` instead: pad plane and side view (z vs time bucket) in two windows.

## Step 5. Read raw data in your own code

```bash
root -l -b -q "$E/step5_read_raw.C(\"run_1240\", \"ggNoise1238.root\", 5, \"raw_pads.root\")"
```

For each event, `STCore::GetRawEvent(i)` gives an `STRawEvent`; for each of its pads (`STPad`), `GetADC(tb)` gives the subtracted waveform and `GetRawADC(tb)` the raw one. The macro stores every pad with a maximum above 50 ADC in the tree `pads` (event, eventID, row, layer, maxADC, maxTb) and sums the maxima in `sumMaxADC`. Start from it for your own analysis.

```
event 0 (ID 426792): 12096 pads, 9030 above 50 ADC
...
wrote raw_pads.root: 38563 pads
```

![sum of maximum ADC](images/step5_sum.png)

## Step 6. Read a reconstruction file

Reconstruction (SpiRITROOT on a cluster) writes the tree `cbmsim` with hit clusters (`STHitCluster`), helix tracks (`STHelixTrack`), fitted tracks (`STRecoTrack`) and vertices.

```bash
root -l "$E/step6_read_reco.C(\"run1240_s00.reco.root\", 2)"
```

This counts clusters and helix tracks over all events and draws the clusters of entry 2 by charge.

![clusters](images/step6_clusters.png)

## Step 7. Event display of a reconstruction file

```bash
root -l "$E/step7_draw_event.C(\"run1240_s00.reco.root\", 2)"
```

Top view (z vs x) and side view (z vs y) of the clusters, with the helix tracks drawn over them. Use `next()` or `ev(N)` to move.

![event display](images/step7_event.png)

## Files

| file | step |
|---|---|
| `step1_make_datalist.sh` | 1: raw file list |
| `step2_generate_metadata.C` | 2: meta data from the raw files |
| `step3_gg_noise_run.C` | 3: GG noise run of a run (`gg_noise_run`, `gg_noise_file` for other macros) |
| `open_run.C` | the run setup shared by steps 4 and 5 |
| `step4_quick_viewer.C` | 4: pad plane and waveforms |
| `step5_read_raw.C` | 5: raw data to a TTree |
| `step6_read_reco.C` | 6: clusters and helix tracks |
| `step7_draw_event.C` | 7: 2D event display |

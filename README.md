# SpiRITROOT-ReadOnly

A small library for looking at SpiRIT TPC data without the full SpiRITROOT (FairRoot, FairSoft, GENFIT, Geant).

- **Read reconstruction files**: the data classes of SpiRITROOT (`STHitCluster`, `STHelixTrack`, `STRecoTrack`, `STVertex`, `STdEdxPoint`, ...) with their ROOT dictionaries, so `cbmsim` trees written by SpiRITROOT open in plain ROOT.
- **Decode raw data**: the GET decoder and `STCore` for 2024 FRIBDAQ runs (12 CoBo, one file series per CoBo), with the pad maps, gating grid noise subtraction and meta data, to draw the pad plane of an event.

It needs only ROOT (6.x) and CMake.

## Quick start

From nothing to the event viewer of one run. Copy the blocks in order.

**1. Build once** (details in [Install](#install)):

```bash
git clone https://github.com/ejungwoo/SpiRITROOT-ReadOnly.git
cd SpiRITROOT-ReadOnly
cmake -S . -B build && cmake --build build -j8
REPO=$PWD
```

**2. Go to the folder that holds the run folder, and copy the logon there.** ROOT loads the library only through `.rootlogon.C` in the folder where it starts:

```bash
cd ~/data/spirit/raw        # your folder; it holds run_1240/
cp $REPO/build/rootlogon.C .rootlogon.C
```

**3. Arrange the run folder.** One folder per CoBo with its raw files, and the GG noise file anywhere (here `../ggNoise/`):

```
~/data/spirit/raw/run_1240/cobo00/29Jun2024-111555-run-1240-00.evt
...
~/data/spirit/raw/run_1240/cobo11/29Jun2024-111555-run-1240-00.evt
~/data/spirit/ggNoise/ggNoise1238.root
```

**4. List the raw files and make the meta data** (skip this if `run_1240` already has `dataList.txt`, `metadataList.txt` and `metadata/`; step 2 replaces existing meta data, for example a full-run copy from HOKUSAI, by the meta data of the files present):

```bash
$REPO/examples/step1_make_datalist.sh run_1240
root -l -b -q "$REPO/examples/step2_generate_metadata.C(1240, \"run_1240/dataList.txt\", \".\")"
```

**5. Look at events.** Every argument goes inside the quotes:

```bash
root -l "$REPO/examples/step4_quick_viewer.C(\"run_1240\", \"../ggNoise/ggNoise1238.root\")"
```

Click a pad for its waveform; the Next and Prev buttons change the event. [`examples/README.md`](examples/README.md) explains every step and goes on to reading the data in your own code.

Common errors:

| message | cause and fix |
|---|---|
| `unknown type name 'STCore'`, `use of undeclared identifier` | The library is not loaded: there is no `.rootlogon.C` where ROOT started. Do step 2 in that folder, or start ROOT in the folder that has it. |
| `FAILED loading .../libSpiRIROOT-ReadOnly.dylib`, `Symbol not found` | ROOT was upgraded or the library was not built. Build again: `rm -rf build && cmake -S . -B build && cmake --build build -j8`. |
| a macro prints `usage: ...` | It was started without its arguments. Give them inside the quotes as in step 5. |
| `no run_1240/dataList.txt (step 1)` | Relative paths start from the folder where ROOT started. Start ROOT in the folder that holds `run_1240`, or give full paths. |
| `no .../parameters/ST.parameters.2024Spring.par` | `SPIRITROOT_READONLY` is not set: the `.rootlogon.C` is an old copy. Copy `build/rootlogon.C` again. |

## Install

macOS:

```bash
brew install root cmake
git clone https://github.com/ejungwoo/SpiRITROOT-ReadOnly.git
cd SpiRITROOT-ReadOnly
cmake -S . -B build && cmake --build build -j8
```

Linux: install ROOT (e.g. from your distribution or https://root.cern/install/) and CMake, then the same `git clone` and `cmake` lines. The library is `build/libSpiRIROOT-ReadOnly.so` instead of `.dylib`.

Windows: use WSL (Ubuntu) and follow the Linux steps.

When ROOT is upgraded (for example by `brew upgrade`), the library no longer loads (`Symbol not found ...`). Build it again in a new folder:

```bash
rm -rf build && cmake -S . -B build && cmake --build build -j8
```

## Load the library: rootlogon

CMake writes `build/rootlogon.C`, which loads the library by its absolute path (`.dylib` or `.so`) and sets `SPIRITROOT_READONLY` to this repository folder. Use it in one of two ways:

- For one working folder: `cp <repo>/build/rootlogon.C <work>/.rootlogon.C`. ROOT started in `<work>` loads the library.
- For every ROOT session: add `Rint.Logon: <repo>/build/rootlogon.C` to `~/.rootrc`.

ROOT then prints `++ SpiRITROOT-ReadOnly (...)`.

## Examples

[`examples/`](examples/README.md) walks through one run step by step: put the raw files in place and list them, make the meta data, pick the gating grid noise file, look at events in a quick viewer (pad plane and pad waveforms), read raw data into a TTree, read a reconstruction file, and draw an event display. Each step is one macro, checked on run 1240.

The meta data do not have to be downloaded: `examples/step2_generate_metadata.C` makes them from the raw files, also from files cut short (only the start of a run copied). Checked with the first 100 MB of each CoBo of run 1240: the 712 frames per CoBo agree with the HOKUSAI meta data in every field (data file, event ID, event time, start and end byte).

## Parameters

`parameters/` has what the raw decoding needs for the 2024 runs:

- `ST.parameters.2024Spring.par`: number of time buckets and which map files to use (`UAMapFile` 3, `AGETMapFile` 2)
- `ST.files.par`: the list those indices point to
- `UnitAsAd.map.RIKEN_20150820`, `AGET.map.RIGID`: the pad maps

`STParReader::GetFilePar` finds `ST.files.par` next to the parameter file and resolves its `parameters/...` lines against the folder above it, so the files work from this repository. Only indices 2 and 3 of `ST.files.par` are included here; the other lines name files of the full SpiRITROOT.

### Gating grid noise run of each run: `ggNoiseRuns.txt`

The gating grid (GG) noise to subtract depends on the run. `parameters/ggNoiseRuns.txt` lists, per run range, the GG run and where its `ggNoise` file is:

```
# first_run  last_run  gg_run  experiment  file
1239  1249  1238   2024_124Xe   /data/RB230064/common_2024/ggNoise/ggNoise1238.root
```

The answer for a run is the first line with `first_run <= run <= last_run`. For example, in a shell:

```bash
awk -v r=1240 '!/^#/ && NF && $1<=r && r<=$2 {print $3, $5; exit}' parameters/ggNoiseRuns.txt
```

What it covers:

- **2024-06, 124Xe**: the ranges of `run_reco_bulk2024.C` (the 2024 production macro on HOKUSAI). Runs outside them keep its default, GG run 1177, which is the last 2024 line.
- **2024-11, 136Xe**: GG runs 1815, 1917 and 1918, from the same macro. The macro looks for these files in `common_2024/ggNoise/`, but they are only in `lokotko/reco_template/parameters/` on HOKUSAI; the table gives that location. Production logs from 2025-01 to 2025-04 show `ggNoise1815.root does not exist`, so those reconstructions ran without GG noise subtraction. The 2026 production (`BulkReconstruction2026/run_reco_bulk2026.C`) uses GG run 1177 for all 136Xe runs instead; the table keeps the 136Xe GG runs.
- **2016, Sn+Sn**: the "GG Run #" column of `parameters/runDB.csv` in the full SpiRITROOT (C. Y. Tsang, 2020). These files were on the MSU cluster and are not on HOKUSAI.

## Limits

- No FairRoot classes, no genfit, no Geant: it cannot run the reconstruction or read `FairEventHeader`, `STBeamInfo`, genfit tracks and similar branches.
- `STPlot::SetUseCut` has no effect.
- The raw decoding is set up for the 2024 FRIBDAQ data (separated CoBo files). Older GET data formats are in the decoder but not tested here.

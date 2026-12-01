# SpiRITROOT-ReadOnly

A small library for looking at SpiRIT TPC data without the full SpiRITROOT (FairRoot, FairSoft, GENFIT, Geant).

- **Read reconstruction files**: the data classes of SpiRITROOT (`STHitCluster`, `STHelixTrack`, `STRecoTrack`, `STVertex`, `STdEdxPoint`, ...) with their ROOT dictionaries, so `cbmsim` trees written by SpiRITROOT open in plain ROOT.
- **Decode raw data**: the GET decoder and `STCore` for 2024 FRIBDAQ runs (12 CoBo, one file series per CoBo), with the pad maps, gating grid noise subtraction and meta data, to draw the pad plane of an event.

It needs only ROOT (6.x) and CMake.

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

The macros are in `macros/`.

### Read a reconstruction file

```bash
root -l '<repo>/macros/read_reco.C("run1240_s00.reco.root")'
```

This counts `STHitCluster` and `STHelixTrack` over all events and draws the clusters of event 0 on the pad plane (z vs x). `read_reco.C("file", 3)` draws event 3. Warnings such as `no dictionary for class FairEventHeader` are harmless: those branches belong to FairRoot or genfit classes that this library does not have.

### See an event in raw data

A run folder holds:

- `dataList.txt`: the raw files, CoBo by CoBo. A file ending with `00.evt` starts the next CoBo.
- `metadataList.txt` and `metadata/`: for each CoBo, where every event is in the raw files.

```bash
root -l '<repo>/macros/raw_pad_plane.C("run_1240", "ggNoise1238.root")'
```

This draws the pad plane and the side view of the first event. `next()` goes to the next event, and clicking a pad shows its waveform. The second argument is the gating grid noise file of the run; with `""` the noise is not subtracted. The pad maps and the number of time buckets come from `parameters/`.

### Make the meta data from the raw files

The meta data do not have to be downloaded. `generate_metadata.C` scans the raw files and writes them:

```bash
root -l -b -q '<repo>/macros/generate_metadata.C(1240, "run_1240/dataList.txt", "out")'
```

This writes `out/run_1240/metadata/*.meta.C<i>.root`, `metadataList.txt` and a copy of `dataList.txt`, so `out/run_1240` is a run folder for `raw_pad_plane.C`. Raw files cut short (only the start of a run copied) are fine: the scan stops at the last complete frame.

Checked with the first 100 MB of each CoBo of run 1240: the 712 frames per CoBo agree with the HOKUSAI meta data in every field (data file, event ID, event time, start and end byte). The scan took a few seconds.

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
- **2024-11, 136Xe**: GG runs 1815, 1917 and 1918, from the same macro. The macro looks for these files in `common_2024/ggNoise/`, but they are only in `lokotko/reco_template/parameters/` on HOKUSAI; the table gives that location. Production logs from 2025-01 to 2025-04 show `ggNoise1815.root does not exist`, so those reconstructions ran without GG noise subtraction.
- **2016, Sn+Sn**: the "GG Run #" column of `parameters/runDB.csv` in the full SpiRITROOT (C. Y. Tsang, 2020). These files were on the MSU cluster and are not on HOKUSAI.

## Limits

- No FairRoot classes, no genfit, no Geant: it cannot run the reconstruction or read `FairEventHeader`, `STBeamInfo`, genfit tracks and similar branches.
- `STPlot::SetUseCut` has no effect.
- The raw decoding is set up for the 2024 FRIBDAQ data (separated CoBo files). Older GET data formats are in the decoder but not tested here.

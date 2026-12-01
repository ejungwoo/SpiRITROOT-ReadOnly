// Step 3: which gating grid (GG) noise file goes with a run.
// The GG noise (pick-up from the gating grid switching) is measured in dedicated runs and subtracted pad by pad.
// $SPIRITROOT_READONLY/parameters/ggNoiseRuns.txt lists, per run range, the GG run and where its file is.
// usage: root -l -b -q 'step3_gg_noise_run.C(1240, "/path/to/ggNoise")'   (second argument: local folder to check, optional)
// Other macros can call gg_noise_run(run), gg_noise_file(run) and gg_noise_local(run, dir) after .L step3_gg_noise_run.C

// the first line of the table with first_run <= run <= last_run; columns: first last gg experiment file
bool gg_noise_row(int run, int &gg, TString &experiment, TString &file)
{
  std::ifstream table(TString(gSystem->Getenv("SPIRITROOT_READONLY")) + "/parameters/ggNoiseRuns.txt");
  std::string line;
  while (std::getline(table, line)) {
    if (line.empty() || line[0] == '#') continue;
    std::istringstream in(line);
    int first, last;
    std::string ex, f;
    if (!(in >> first >> last >> gg >> ex >> f)) continue;
    if (first <= run && run <= last) { experiment = ex; file = f; return true; }
  }
  return false;
}

int gg_noise_run(int run) { int gg = -1; TString ex, f; gg_noise_row(run, gg, ex, f); return gg; }
TString gg_noise_file(int run) { int gg; TString ex, f; gg_noise_row(run, gg, ex, f); return f; }
// the GG noise file of the run in a local folder: dir/ggNoise<gg>.root if it exists, otherwise ""
TString gg_noise_local(int run, TString dir)
{
  int gg = gg_noise_run(run);
  if (gg < 0 || dir == "") return "";
  TString path = Form("%s/ggNoise%04d.root", dir.Data(), gg);
  return gSystem->AccessPathName(path) ? "" : path;  // AccessPathName is true when the file is missing
}

void step3_gg_noise_run(int run = 1240, TString dir = "")
{
  int gg;
  TString experiment, file;
  if (!gg_noise_row(run, gg, experiment, file)) { cout << "run " << run << " is not in ggNoiseRuns.txt" << endl; return; }
  cout << "run " << run << " (" << experiment << "): GG noise run " << gg << endl;
  cout << "  file on HOKUSAI: " << file << endl;
  if (dir == "") { cout << "  give a local folder as the second argument to check for the file there" << endl; return; }
  TString local = gg_noise_local(run, dir);
  if (local != "") cout << "  local file: " << local << " (found)" << endl;
  else cout << "  local file: " << Form("%s/ggNoise%04d.root", dir.Data(), gg) << " (missing): copy it from HOKUSAI"
            << ", or with spirit_lg ./fetch_raw.sh " << run << endl;
}

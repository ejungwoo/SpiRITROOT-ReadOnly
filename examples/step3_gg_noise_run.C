// Step 3: which gating grid (GG) noise file goes with a run.
// The GG noise (pick-up from the gating grid switching) is measured in dedicated runs and subtracted pad by pad.
// $SPIRITROOT_READONLY/parameters/ggNoiseRuns.txt lists, per run range, the GG run and where its file is.
// usage: root -l -b -q 'step3_gg_noise_run.C(1240)'
// Other macros can call gg_noise_run(run) and gg_noise_file(run) after .L step3_gg_noise_run.C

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

void step3_gg_noise_run(int run = 1240)
{
  int gg;
  TString experiment, file;
  if (!gg_noise_row(run, gg, experiment, file)) { cout << "run " << run << " is not in ggNoiseRuns.txt" << endl; return; }
  cout << "run " << run << " (" << experiment << "): GG noise run " << gg << endl;
  cout << "  file on HOKUSAI: " << file << endl;
  cout << "  copy it next to your data and pass the local path to step4_quick_viewer.C or step5_read_raw.C" << endl;
}

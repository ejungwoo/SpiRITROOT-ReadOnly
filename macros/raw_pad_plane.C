// Pad plane (top view) and side view of one event straight from 2024 FRIBDAQ raw data. No gain calibration.
// runDir holds dataList.txt (raw files, CoBo by CoBo; a file ending with "00.evt" starts the next CoBo) and
// metadataList.txt + metadata/ (download them, or make them with generate_metadata.C).
// usage: root -l 'raw_pad_plane.C("run_1240", "ggNoise1238.root")'   then next() for the next event
//        root -l 'raw_pad_plane.C("run_1240", "", 5)'                 frame 5, no gating grid noise subtraction
// The maps and NumTbs come from $SPIRITROOT_READONLY/parameters (set by the rootlogon of this library).
STCore *fCore = nullptr;
STPlot *fPlot = nullptr;

void next(Int_t frame = -1)
{
  fPlot->DrawPadplane(frame);
  fPlot->DrawSideview(fCore->GetEventID());
}

void raw_pad_plane(TString runDir, TString ggNoise = "", Int_t frame = 0)
{
  TString par = TString(gSystem->Getenv("SPIRITROOT_READONLY")) + "/parameters/ST.parameters.2024Spring.par";
  auto reader = new STParReader(par);
  if (!reader->IsGood()) { cout << "no parameter file " << par << " (load the rootlogon of this library)" << endl; return; }

  fCore = new STCore(kTRUE);  // kTRUE = FRIBDAQ data
  fCore->SetUseSeparatedData(kTRUE);
  std::ifstream list((runDir + "/dataList.txt").Data());
  TString line;
  Int_t cobo = -1;
  while (line.ReadLine(list)) {
    if (line.IsWhitespace()) continue;
    if (line.EndsWith("00.evt")) cobo++;
    fCore->AddData(line, cobo);
  }

  fCore->SetUAMap(reader->GetFilePar(reader->GetIntPar("UAMapFile")));
  fCore->SetAGETMap(reader->GetFilePar(reader->GetIntPar("AGETMapFile")));
  fCore->SetFPNPedestal(10);
  fCore->SetData(0);
  fCore->SetNumTbs(reader->GetIntPar("NumTbs"));
  if (ggNoise != "") {
    fCore->SetGGNoiseData(ggNoise);
    fCore->InitGGNoiseSubtractor();
  }

  std::ifstream metaList((runDir + "/metadataList.txt").Data());
  if (!metaList) { cout << "no " << runDir << "/metadataList.txt: make it with generate_metadata.C" << endl; return; }
  for (Int_t i = 0; i <= cobo && line.ReadLine(metaList); i++)
    fCore->LoadMetaData(runDir + "/" + line, i);

  fPlot = fCore->GetSTPlot();
  next(frame);
  cout << "next() or next(N) for another event; click a pad for its waveform." << endl;
}

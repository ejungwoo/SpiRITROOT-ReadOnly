// Shared by step4_quick_viewer.C and step5_read_raw.C: set up STCore for one run folder.
// runDir holds dataList.txt (step 1) and metadataList.txt + metadata/ (step 2).
// ggFile is the GG noise file of the run (step 3); "" decodes without GG noise subtraction.
// The pad maps and the number of time buckets come from $SPIRITROOT_READONLY/parameters.
STCore *open_run(TString runDir, TString ggFile, Int_t &numTbs)
{
  TString par = TString(gSystem->Getenv("SPIRITROOT_READONLY")) + "/parameters/ST.parameters.2024Spring.par";
  auto reader = new STParReader(par);
  if (!reader->IsGood()) { cout << "no " << par << ": load the rootlogon of this library first" << endl; return nullptr; }

  auto core = new STCore(kTRUE);  // kTRUE = FRIBDAQ data (2024)
  core->SetUseSeparatedData(kTRUE);  // one file series per CoBo
  std::ifstream list((runDir + "/dataList.txt").Data());
  if (!list) { cout << "no " << runDir << "/dataList.txt (step 1)" << endl; return nullptr; }
  TString line;
  Int_t cobo = -1;
  while (line.ReadLine(list)) {
    if (line.IsWhitespace()) continue;
    if (line.EndsWith("00.evt")) cobo++;  // a -00.evt file starts the next CoBo
    core->AddData(line, cobo);
  }

  core->SetUAMap(reader->GetFilePar(reader->GetIntPar("UAMapFile")));      // CoBo/AsAd -> pad plane
  core->SetAGETMap(reader->GetFilePar(reader->GetIntPar("AGETMapFile")));  // AGET channel -> pad
  core->SetFPNPedestal(10);  // pedestal from the fixed pattern noise channels
  core->SetData(0);
  numTbs = reader->GetIntPar("NumTbs");
  core->SetNumTbs(numTbs);
  if (ggFile != "") {
    core->SetGGNoiseData(ggFile);
    core->InitGGNoiseSubtractor();
  }

  std::ifstream metaList((runDir + "/metadataList.txt").Data());
  if (!metaList) { cout << "no " << runDir << "/metadataList.txt (step 2)" << endl; return nullptr; }
  for (Int_t i = 0; i <= cobo && line.ReadLine(metaList); i++)
    core->LoadMetaData(runDir + "/" + line, i);
  return core;
}

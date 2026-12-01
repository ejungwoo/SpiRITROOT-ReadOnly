// Generate the meta data of a 2024 FRIBDAQ run from its raw files, so the run can be read without downloading metadata.
// The decoder scans every frame and writes, per CoBo, the byte range of each event:
//   <outDir>/run_NNNN/metadata/<first file of the CoBo>.meta.C<cobo>.root   (tree MetaData)
//   <outDir>/run_NNNN/metadataList.txt   (one line per CoBo, the paths above relative to run_NNNN)
//   <outDir>/run_NNNN/dataList.txt       (a copy of dataList)
// dataList: text file with the raw file paths, CoBo by CoBo in order; a file ending with "00.evt" starts the next CoBo
// (the same rule as /data/RB230064/lokotko/reco_template/generateMetadata/generateMetadata.C on HOKUSAI).
// usage: root -l -b -q 'step2_generate_metadata.C(1240, "run_1240/dataList.txt", "out")'
// Truncated raw files are fine: the scan stops at the last complete frame.
// Existing meta data in run_NNNN (for example a full-run copy from HOKUSAI) are replaced by those of the files present.
// Checked on the first 100 MB of each CoBo of run 1240: all 712 frames per CoBo agree with the HOKUSAI meta data.
void step2_generate_metadata(Int_t runNo = -1, TString dataList = "", TString outDir = ".")
{
  if (runNo < 0 || dataList == "") {
    cout << "usage: root -l -b -q 'step2_generate_metadata.C(1240, \"run_1240/dataList.txt\", \".\")'" << endl;
    cout << "       writes <outDir>/run_NNNN/metadata/ and metadataList.txt" << endl;
    return;
  }
  auto core = new STCore(kTRUE);  // kTRUE = FRIBDAQ data
  core -> SetUseSeparatedData(kTRUE);

  std::ifstream list(dataList.Data());
  TString file;
  Int_t cobo = -1;
  std::vector<TString> first;
  while (file.ReadLine(list)) {
    if (file.IsWhitespace()) continue;
    if (file.EndsWith("00.evt")) { cobo++; first.push_back(file); }
    core -> AddData(file, cobo);
  }
  if (cobo < 0) { cout << "no raw file in " << dataList << endl; return; }
  cout << "run " << runNo << ": " << cobo + 1 << " CoBo from " << dataList << endl;

  // SaveMetaData writes run_NNNN/metadata/... below the working directory
  gSystem -> mkdir(outDir, kTRUE);
  TString here = gSystem -> WorkingDirectory();
  gSystem -> ChangeDirectory(outDir);
  core -> SetData(0);
  core -> GenerateMetaData(runNo);

  std::ofstream metaList(Form("run_%04d/metadataList.txt", runNo));
  for (Int_t i = 0; i <= cobo; i++)
    metaList << Form("metadata/%s.meta.C%d.root", gSystem -> BaseName(first[i]), i) << endl;
  metaList.close();
  gSystem -> ChangeDirectory(here);
  // keep the raw file list next to the metadata, so the folder is a complete run directory (step4_quick_viewer.C)
  TString listCopy = outDir + Form("/run_%04d/dataList.txt", runNo);
  FileStat_t a, b;
  bool same = !gSystem->GetPathInfo(dataList, a) && !gSystem->GetPathInfo(listCopy, b) && a.fDev == b.fDev && a.fIno == b.fIno;
  if (!same) gSystem -> CopyFile(dataList, listCopy, kTRUE);
  cout << "wrote " << outDir << Form("/run_%04d/metadataList.txt", runNo) << endl;
}

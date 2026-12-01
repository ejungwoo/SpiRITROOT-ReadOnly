// Read a SpiRITROOT reconstruction file: STHitCluster and STHelixTrack of every event, and the clusters of one event.
// usage: root -l 'step6_read_reco.C("run1240_s00.reco.root")'          (needs the rootlogon of this library)
//        root -l 'step6_read_reco.C("run1240_s00.reco.root", 3)'       draws event 3 instead of event 0
// The branches are TClonesArray in the tree cbmsim; branches written by FairRoot classes (FairEventHeader, genfit, ...)
// have no dictionary here and print a warning, which is harmless.
void step6_read_reco(const char *file = "", Long64_t drawEvent = 0)
{
  if (TString(file) == "") {
    cout << "usage: root -l 'step6_read_reco.C(\"run1240_s00.reco.root\", 2)'" << endl;
    return;
  }
  TChain chain("cbmsim");
  chain.Add(file);
  chain.SetBranchStatus("*", 0);
  chain.SetBranchStatus("STHitCluster*", 1);
  chain.SetBranchStatus("STHelixTrack*", 1);
  TClonesArray *clusters = nullptr, *helices = nullptr;
  chain.SetBranchAddress("STHitCluster", &clusters);
  chain.SetBranchAddress("STHelixTrack", &helices);

  auto plane = new TH2D("plane", Form("%s, event %lld;z (mm);x (mm);charge (ADC)", file, drawEvent), 224, 0, 1344, 216, -432, 432);
  Long64_t nClusters = 0, nHelices = 0;
  for (Long64_t e = 0; e < chain.GetEntries(); e++) {
    chain.GetEntry(e);
    nClusters += clusters->GetEntriesFast();
    nHelices += helices->GetEntriesFast();
    if (e != drawEvent) continue;
    for (int i = 0; i < clusters->GetEntriesFast(); i++) {
      auto c = (STHitCluster *) clusters->At(i);
      plane->Fill(c->GetZ(), c->GetX(), c->GetCharge());
    }
    cout << Form("event %lld: %d clusters, %d helix tracks", e, clusters->GetEntriesFast(), helices->GetEntriesFast()) << endl;
  }
  cout << Form("%lld events, %lld clusters, %lld helix tracks", chain.GetEntries(), nClusters, nHelices) << endl;

  gStyle->SetOptStat(0);
  auto cvs = new TCanvas("read_reco", "", 1200, 800);
  plane->Draw("colz");
}

// Step 7: 2D event display of a reconstruction file: hit clusters (charge in color) and helix tracks (black lines),
// top view (z vs x) and side view (z vs y). No OpenGL needed.
// usage: root -l 'step7_draw_event.C("run1240_s00.reco.root")'   then next() or ev(5)
//        step7_draw_event("file", 3, "event.png") draws entry 3 and saves the picture.
TChain *fChain = nullptr;
TClonesArray *fClusters = nullptr, *fHelices = nullptr;
TCanvas *fCvs = nullptr;
TH2D *fZX = nullptr, *fZY = nullptr;
std::vector<TObject *> fDrawn;
TString fFile;
Long64_t fEvent = 0;

void ev(Long64_t event, const char *png = "")
{
  if (event < 0 || event >= fChain->GetEntries()) { cout << "entry out of range: " << event << endl; return; }
  fEvent = event;
  fChain->GetEntry(event);
  for (auto obj : fDrawn) delete obj;
  fDrawn.clear();
  fZX->Reset();
  fZY->Reset();

  int nClusters = 0;
  for (int i = 0; i < fClusters->GetEntriesFast(); i++) {
    auto c = (STHitCluster *) fClusters->At(i);
    if (!std::isfinite(c->GetCharge() + c->GetX() + c->GetY() + c->GetZ())) continue;
    fZX->Fill(c->GetZ(), c->GetX(), c->GetCharge());
    fZY->Fill(c->GetZ(), c->GetY(), c->GetCharge());
    nClusters++;
  }
  fCvs->cd(1);
  fZX->SetTitle(Form("%s  entry %lld  clusters %d  helices %d;z (mm);x (mm)", gSystem->BaseName(fFile), event, nClusters, fHelices->GetEntriesFast()));
  fZX->Draw("colz");
  fCvs->cd(2);
  fZY->Draw("colz");

  // each helix is drawn from its first to its last cluster
  for (int iPad = 1; iPad <= 2; iPad++) {
    fCvs->cd(iPad);
    for (int i = 0; i < fHelices->GetEntriesFast(); i++) {
      auto h = (STHelixTrack *) fHelices->At(i);
      if (!(h->GetHelixRadius() > 0)) continue;
      const int nPoints = 60;
      auto g = new TGraph(nPoints);
      double head = h->GetAlphaHead(), tail = h->GetAlphaTail();
      for (int p = 0; p < nPoints; p++) {
        TVector3 q = h->PositionByAlpha(head + (tail - head)*p/(nPoints - 1));
        g->SetPoint(p, q.Z(), iPad == 1 ? q.X() : q.Y());
      }
      g->Draw("l");
      fDrawn.push_back(g);
    }
  }
  fCvs->Modified();
  fCvs->Update();
  if (TString(png) != "") fCvs->SaveAs(png);
}

void next() { ev(fEvent + 1); }

void step7_draw_event(const char *file = "", Long64_t event = 0, const char *png = "")
{
  if (TString(file) == "") {
    cout << "usage: root -l 'step7_draw_event.C(\"run1240_s00.reco.root\", 2)'" << endl;
    return;
  }
  fFile = file;
  fChain = new TChain("cbmsim");
  fChain->Add(file);
  fChain->SetBranchStatus("*", 0);
  fChain->SetBranchStatus("STHitCluster*", 1);
  fChain->SetBranchStatus("STHelixTrack*", 1);
  fChain->SetBranchAddress("STHitCluster", &fClusters);
  fChain->SetBranchAddress("STHelixTrack", &fHelices);

  gStyle->SetOptStat(0);
  fCvs = new TCanvas("cvs", "SpiRIT event", 1200, 900);
  fCvs->Divide(1, 2);
  fCvs->cd(1)->SetLogz();
  fCvs->cd(2)->SetLogz();
  fZX = new TH2D("hZX", ";z (mm);x (mm)", 112, 0, 1344, 108, -432, 432);
  fZY = new TH2D("hZY", ";z (mm);y (mm)", 112, 0, 1344, 56, -560, 0);
  cout << fChain->GetEntries() << " entries. next() or ev(N) to move." << endl;
  ev(event, png);
}

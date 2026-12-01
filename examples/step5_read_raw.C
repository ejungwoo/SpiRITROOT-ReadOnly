// Step 5: read raw data in code. For the first nEvents events, every pad's maximum ADC (after pedestal and GG noise
// subtraction) and the time bucket of the maximum go into a TTree; a histogram adds up the maximum ADC per pad.
// usage: root -l -b -q 'step5_read_raw.C("run_1240", "ggNoise1238.root", 20, "raw_pads.root")'
// Output: tree "pads" (event, eventID, row, layer, maxADC, maxTb) and TH2D "sumMaxADC" (layer vs row) in the output file.
#include "open_run.C"

void step5_read_raw(TString runDir = "", TString ggFile = "", Int_t nEvents = 10, TString out = "raw_pads.root", Double_t threshold = 50)
{
  if (runDir == "") {
    cout << "usage: root -l -b -q 'step5_read_raw.C(\"run_1240\", \"ggNoise1238.root\", 5, \"raw_pads.root\")'" << endl;
    return;
  }
  Int_t numTbs = 0;
  auto core = open_run(runDir, ggFile, numTbs);
  if (!core) return;

  TFile file(out, "recreate");
  Int_t event, eventID, row, layer, maxTb;
  Double_t maxADC;
  TTree tree("pads", Form("pads with maximum ADC above %g, %s", threshold, runDir.Data()));
  tree.Branch("event", &event);     // index of the event in the meta data
  tree.Branch("eventID", &eventID); // event ID in the raw data
  tree.Branch("row", &row);         // 0-107 along x, 8 mm
  tree.Branch("layer", &layer);     // 0-111 along z (beam), 12 mm
  tree.Branch("maxADC", &maxADC);
  tree.Branch("maxTb", &maxTb);     // time bucket of the maximum: the drift time, so the height y
  TH2D sum("sumMaxADC", Form("%s, sum of the maximum ADC over %d events;Pad layer;Pad row", runDir.Data(), nEvents), 112, -0.5, 111.5, 108, -0.5, 107.5);

  for (event = 0; event < nEvents; event++) {
    STRawEvent *raw = core->GetRawEvent(event);  // the event at this index of the meta data
    if (!raw) { cout << "no event at " << event << endl; break; }
    eventID = raw->GetEventID();
    Int_t nAbove = 0;
    for (Int_t i = 0; i < raw->GetNumPads(); i++) {
      STPad *pad = raw->GetPad(i);
      row = pad->GetRow();
      layer = pad->GetLayer();
      maxADC = 0;
      maxTb = 0;
      for (Int_t tb = 0; tb < numTbs; tb++)
        if (pad->GetADC(tb) > maxADC) { maxADC = pad->GetADC(tb); maxTb = tb; }  // GetRawADC(tb) is before subtraction
      if (maxADC < threshold) continue;
      sum.Fill(layer, row, maxADC);
      tree.Fill();
      nAbove++;
    }
    cout << Form("event %d (ID %d): %d pads, %d above %g ADC", event, eventID, raw->GetNumPads(), nAbove, threshold) << endl;
  }
  file.Write();
  cout << "wrote " << out << ": " << tree.GetEntries() << " pads" << endl;
}

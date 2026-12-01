// Step 4: look at events in raw data. No gain calibration.
// Panel mode (default): pad plane (top view, z vs x, maximum ADC of each pad) with Next/Prev buttons; click a pad and
// its raw waveform and its noise-subtracted waveform appear below.
// usage: root -l 'step4_quick_viewer.C("run_1240", "ggNoise1238.root")'      then next(), prev(), next(N)
//        root -l 'step4_quick_viewer.C("run_1240", "", "event.png")'          no GG subtraction, save the first event
//        root -l 'step4_quick_viewer.C("run_1240", "ggNoise1238.root", "", false)'   STPlot pad plane + side view
//        set_gain(91, 10) multiplies the pads of layer >= 91 by 10 in the pad plane (for low voltage runs); set_gain(91, 1) undoes it.
#include "open_run.C"

STCore *fCore = nullptr;
STPlot *fPlot = nullptr;
TCanvas *fPanel = nullptr;
TPad *fPadPlane = nullptr, *fPadRaw = nullptr, *fPadAdc = nullptr;
TH2D *fPlaneHist = nullptr;
TMarker *fMarker = nullptr;
STRawEvent *fEvent = nullptr;
TString fPanelTitle;
Int_t fNumTbs = 0;
Int_t fFrame = -1;  // index of the event on screen in the meta data; the title shows its event ID
Int_t fGainLayer = 0;
double fGainFactor = 1;

void draw_frame(TPad *pad, const char *title, double yMax)
{
  pad->cd();
  pad->Clear();
  pad->DrawFrame(-10, -10, fNumTbs + 10, yMax, title);
  pad->Modified();
}

void draw_waveform(TPad *pad, int n, double *x, double *y)
{
  pad->cd();
  auto graph = new TGraph(n, x, y);
  graph->SetBit(kCanDelete);
  graph->SetLineColor(kRed);
  graph->Draw("L");
  pad->Modified();
}

void draw_pad(int row, int layer)
{
  auto pad = fEvent->GetPad(row, layer);
  if (!pad) { cout << "no pad at row " << row << ", layer " << layer << endl; return; }
  double tb[512], raw[512], adc[512];
  for (int iTb = 0; iTb < fNumTbs; iTb++) {
    tb[iTb] = iTb;
    raw[iTb] = pad->GetRawADC(iTb);
    adc[iTb] = pad->GetADC(iTb);
  }
  draw_frame(fPadRaw, Form("Raw ADC (row %d, layer %d);Time bucket;ADC", row, layer), 4306);
  draw_waveform(fPadRaw, fNumTbs, tb, raw);
  double adcMax = *std::max_element(adc, adc + fNumTbs);
  draw_frame(fPadAdc, Form("ADC, noise subtracted (row %d, layer %d);Time bucket;ADC", row, layer), TMath::Min(TMath::Max(1.2*adcMax, 200.), 4100.));
  draw_waveform(fPadAdc, fNumTbs, tb, adc);
  fMarker->SetX((layer + 0.5)*12);  // pads are 12 mm (z) x 8 mm (x)
  fMarker->SetY((row + 0.5)*8 - 432);
  fPadPlane->Modified();
  fPanel->Update();
  fPadPlane->cd();
}

void panel_click()
{
  if (gPad != fPadPlane || gPad->GetEvent() != kButton1Down) return;
  double z = gPad->AbsPixeltoX(gPad->GetEventX());
  double x = gPad->AbsPixeltoY(gPad->GetEventY());
  int layer = z/12, row = (x + 432)/8;
  if (z < 0 || layer >= 112 || x < -432 || row >= 108) return;
  draw_pad(row, layer);
}

void draw_panel(Int_t frame = -1)
{
  Int_t target = frame == -1 ? fFrame + 1 : frame;
  auto event = fCore->GetRawEvent(target);
  if (!event) { cout << "no event at " << target << endl; return; }
  fEvent = event;
  fFrame = target;

  fPlaneHist->Reset();
  double max = 0;
  for (Int_t iPad = 0; iPad < fEvent->GetNumPads(); iPad++) {
    auto pad = fEvent->GetPad(iPad);
    double maxADC = 0;
    for (int iTb = 0; iTb < fNumTbs; iTb++) maxADC = TMath::Max(maxADC, (double) pad->GetADC(iTb));
    max = TMath::Max(max, maxADC);  // the color scale stays on the unscaled range
    if (pad->GetLayer() >= fGainLayer) maxADC *= fGainFactor;
    fPlaneHist->SetBinContent(pad->GetLayer() + 1, pad->GetRow() + 1, maxADC);
  }
  TString gainNote = fGainFactor != 1 ? Form(" - layer >= %d x%g", fGainLayer, fGainFactor) : "";
  fPlaneHist->SetTitle(Form(fPanelTitle.Data(), fEvent->GetEventID()) + gainNote);
  fPlaneHist->GetZaxis()->SetRangeUser(0.1, max + 100);
  fMarker->SetX(-1e4);
  draw_frame(fPadRaw, "Raw ADC - click a pad;Time bucket;ADC", 4306);
  draw_frame(fPadAdc, "ADC, noise subtracted - click a pad;Time bucket;ADC", 4106);
  fPadPlane->Modified();
  fPanel->Update();
  fPadPlane->cd();
}

void make_panel(TString name)
{
  fPanel = new TCanvas("fPanel", "", 1200, 1000);
  fPadPlane = new TPad("fPadPlane", "", 0, 0.28, 1, 1);
  fPadRaw = new TPad("fPadRaw", "", 0, 0, 0.5, 0.28);
  fPadAdc = new TPad("fPadAdc", "", 0.5, 0, 1, 0.28);
  fPadPlane->SetMargin(0.08, 0.11, 0.08, 0.07);
  fPadRaw->SetMargin(0.12, 0.03, 0.17, 0.13);
  fPadAdc->SetMargin(0.12, 0.03, 0.17, 0.13);
  for (auto p : {fPadPlane, fPadRaw, fPadAdc}) p->Draw();

  fPanel->cd();
  auto nextButton = new TButton("Next", "next()", 0.89, 0.955, 0.99, 0.995);
  nextButton->SetFillColor(kGray);
  nextButton->Draw();
  auto prevButton = new TButton("Prev", "prev()", 0.01, 0.955, 0.11, 0.995);
  prevButton->SetFillColor(kGray);
  prevButton->Draw();

  fPadPlane->cd();
  fPlaneHist = new TH2D("fPlaneHist", ";z (mm);x (mm)", 112, 0, 1344, 108, -432, 432);
  fPlaneHist->SetStats(0);
  fPlaneHist->SetContour(50);
  fPlaneHist->GetXaxis()->CenterTitle();
  fPlaneHist->GetYaxis()->CenterTitle();
  fPlaneHist->GetYaxis()->SetTitleOffset(0.85);
  fPlaneHist->Draw("colz");
  fMarker = new TMarker(-1e4, 0, 4);
  fMarker->SetMarkerColor(kRed);
  fMarker->SetMarkerSize(2);
  fMarker->Draw();
  fPadPlane->AddExec("click", "panel_click()");
  fPanelTitle = name + " - Event ID: %d (gain not calibrated) - top view";
}

void next(Int_t frame = -1)
{
  if (fPanel) { draw_panel(frame); return; }
  fPlot->DrawPadplane(frame);
  fPlot->DrawSideview(fCore->GetEventID());
}

void prev()
{
  if (fFrame <= 0) { cout << "already at the first event" << endl; return; }
  draw_panel(fFrame - 1);
}

void set_gain(int layer, double factor)
{
  fGainLayer = layer;
  fGainFactor = factor;
  draw_panel(fFrame);
}

void step4_quick_viewer(TString runDir = "", TString ggFile = "", const char *png = "", bool panelMode = true)
{
  if (runDir == "") {
    cout << "usage: root -l 'step4_quick_viewer.C(\"run_1240\", \"ggNoise1238.root\")'" << endl;
    cout << "       run_1240 holds dataList.txt, metadataList.txt and metadata/ (steps 1 and 2); \"\" for no GG file" << endl;
    return;
  }
  fCore = open_run(runDir, ggFile, fNumTbs);
  if (!fCore) return;
  TString name = gSystem->BaseName(runDir);

  if (panelMode) {
    make_panel(name);
    draw_panel(0);
    if (TString(png) != "") fPanel->SaveAs(png);
    cout << "Next button or next(N) for another event; click a pad for its waveforms." << endl;
    return;
  }
  fPlot = fCore->GetSTPlot();
  fPlot->SetPadplaneTitle(name + " - Event ID: %d (gain not calibrated) - top view");
  fPlot->SetSideviewTitle(name + " - Event ID: %d (gain not calibrated) - beam right view");
  auto cvs = fPlot->DrawPadplane(0);
  fPlot->DrawSideview(fCore->GetEventID());
  if (TString(png) != "" && cvs) cvs->SaveAs(png);
  cout << "next() or next(N) for another event; click a pad for its waveform." << endl;
}

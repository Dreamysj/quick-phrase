#include <wx/wx.h>
#include "app/ApplicationImpl.h"

class LightPhraseWxApp : public wxApp {
public:
    bool OnInit() override {
        if (!app_.initialize()) return false;
        app_.run();
        return true;
    }
    int OnExit() override {
        app_.shutdown();
        return wxApp::OnExit();
    }
    lp::ApplicationImpl app_;
};

wxIMPLEMENT_APP(LightPhraseWxApp);

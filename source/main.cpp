#include <switch.h>
#include <pu/Plutonium>
#include <EzBasicApp.hpp>
#include <BootstrapFile.hpp>
#include <Utils.hpp>

int main(int argc, char** argv) {
    // hbloader passes the NRO's own path as argv[0].
    const auto bootstrap = ezbasic::LoadBootstrap(argc > 0 && argv[0] ? argv[0] : "");

    auto renderer_opts = pu::ui::render::RendererInitOptions(SDL_INIT_EVERYTHING, pu::ui::render::RendererHardwareFlags);
    renderer_opts.UseImage(pu::ui::render::ImgAllFlags);
    renderer_opts.SetPlServiceType(PlServiceType_User);
    renderer_opts.AddDefaultAllSharedFonts();
    renderer_opts.AddExtraDefaultFontSize(56);
    renderer_opts.SetInputPlayerCount(1);
    renderer_opts.AddInputNpadStyleTag(HidNpadStyleSet_NpadStandard);
    renderer_opts.AddInputNpadIdType(HidNpadIdType_Handheld);
    renderer_opts.AddInputNpadIdType(HidNpadIdType_No1);

    auto renderer = pu::ui::render::Renderer::New(renderer_opts);
    auto app = EzBasicApp::New(renderer);

    if(bootstrap.error.empty()) {
        app->SetBootstrap(bootstrap.text, bootstrap.sha256, bootstrap.size);
    } else {
        app->SetBootstrapError(bootstrap.error);
    }

    const auto load_rc = app->Load();
    if(R_FAILED(load_rc)) {
        diagAbortWithResult(load_rc);
    }

    app->ShowWithFadeIn();

    return 0;
}

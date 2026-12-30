#pragma once
#include "canvas.h"
#include "launch_state.h"
#include "icons/cinema.h"

namespace spira::ui {
// The view owns artwork and the decoder on the asset worker. Only Launch,
// a small value, crosses from the sample thread.
struct LaunchArt {
    icons::Covers covers,logos;
    icons::Movie film[2];
    icons::Playback status=icons::Playback::Idle;
    icons::Photo leaving;
    int departing=0,strength=0,index=0,part=-1,opacity=0;
    bool missing[2][3]{};
    bool tried=false,mounted=false,addon=false;
    int last_focus=0;
    void draw(Canvas&,Canvas& scratch,const EdenDsmodHostApi*,const Launch&,bool reduced);
};
void landscape(Canvas&,icons::Covers&);
}

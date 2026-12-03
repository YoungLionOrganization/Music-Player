#include "TrackTransition.h"
#include <iostream>
using namespace younglion;

int main()
{
    bool ok=true;
    auto check=[&](bool result,const char *description) {
        if (!result) { std::cerr<<description<<'\n'; ok=false; }
    };
    auto near=[](double a,double b) { return std::abs(a-b)<1e-9; };
    for (const auto mode:{TransitionMode::Fade,TransitionMode::Crossfade,TransitionMode::Mix}) {
        auto start=transitionGains(mode,0),end=transitionGains(mode,1);
        check(start.outgoing==1 && start.incoming==0,"Invalid starting gains");
        check(end.outgoing==0 && end.incoming==1,"Invalid ending gains");
        auto previous=start;
        for(int i=1;i<=1000;++i) {
            auto gain=transitionGains(mode,i/1000.0);
            check(gain.outgoing>=0 && gain.incoming>=0 && gain.outgoing<=1 && gain.incoming<=1,
                  "Gain out of bounds");
            check(gain.outgoing<=previous.outgoing+1e-9 && gain.incoming>=previous.incoming-1e-9,
                  "Non-monotonic gains");
            if(mode==TransitionMode::Crossfade)
                check(near(gain.outgoing+gain.incoming,1),"Linear crossfade sum");
            if(mode==TransitionMode::Mix)
                check(near(gain.outgoing*gain.outgoing+gain.incoming*gain.incoming,1),"Equal-power curve");
            if(mode==TransitionMode::Fade)
                check(gain.outgoing*gain.incoming==0,"Sequential fade overlapped");
            for(double volume:{0.0,0.3,0.7,1.0}) {
                auto scaled=masterGains(gain,volume);
                check(scaled.outgoing>=0 && scaled.incoming>=0 &&
                      scaled.outgoing+scaled.incoming<=1+1e-9 &&
                      scaled.outgoing<=volume+1e-9 && scaled.incoming<=volume+1e-9,
                      "Master volume or overlap headroom");
            }
            previous=gain;
        }
    }
    auto mid=transitionGains(TransitionMode::Fade,0.5);
    check(mid.outgoing==0 && mid.incoming==0,"Fade midpoint is not silent");
    check(transitionGains(TransitionMode::Off,0).incoming==1,"Off mode");
    return ok?0:1;
}

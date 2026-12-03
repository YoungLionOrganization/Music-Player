#pragma once
#include <algorithm>
#include <cmath>

namespace younglion {
enum class TransitionMode { Off=0, Fade=1, Crossfade=2, Mix=3 };
struct TransitionGains { double outgoing, incoming; };
inline TransitionGains transitionGains(TransitionMode mode, double progress)
{
    const double t=std::clamp(progress,0.0,1.0);
    switch(mode) {
    case TransitionMode::Fade:
        return {std::max(0.0,1.0-2.0*t),std::max(0.0,2.0*t-1.0)};
    case TransitionMode::Crossfade: return {1.0-t,t};
    case TransitionMode::Mix:
        if(t==0) return {1,0};
        if(t==1) return {0,1};
        return {std::cos(t*1.5707963267948966),std::sin(t*1.5707963267948966)};
    default: return {0,1};
    }
}
}

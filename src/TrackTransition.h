#pragma once
#include <algorithm>
#include <cmath>
#include <string_view>

namespace younglion {
enum class TransitionMode { Off=0, Fade=1, Crossfade=2, Mix=3 };
struct TransitionGains { double outgoing, incoming; };
inline bool transitionSchemeEligible(std::string_view scheme)
{
    return scheme == "file" || scheme == "content";
}
// A zero-slope envelope at both endpoints avoids sudden gain changes at
// track boundaries while preserving each transition's mixing law.
inline double smoothGainProgress(double progress)
{
    const double t = std::clamp(progress, 0.0, 1.0);
    return t*t*(3.0-2.0*t);
}
// When outputs are written separately, attenuate first. Raising the incoming
// output first can briefly exceed the calculated sum/headroom.
inline bool outgoingFirst(TransitionGains current, TransitionGains target)
{
    return target.outgoing < current.outgoing || target.incoming >= current.incoming;
}
inline TransitionGains transitionGains(TransitionMode mode, double progress)
{
    const double raw=std::clamp(progress,0.0,1.0);
    const double t=smoothGainProgress(raw);
    switch(mode) {
    case TransitionMode::Fade:
        return {1.0-smoothGainProgress(2.0*raw),smoothGainProgress(2.0*raw-1.0)};
    case TransitionMode::Crossfade: return {1.0-t,t};
    case TransitionMode::Mix:
        if(t==0) return {1,0};
        if(t==1) return {0,1};
        return {std::cos(t*1.5707963267948966),std::sin(t*1.5707963267948966)};
    default: return {0,1};
    }
}
// Equal-power overlap can exceed unity for correlated material. Apply
// a common headroom factor at high master volumes; not a DSP limiter.
inline TransitionGains masterGains(TransitionGains gains,double volume)
{
    volume=std::clamp(volume,0.0,1.0);
    const double scale=std::min(volume,1.0/std::max(1.0,gains.outgoing+gains.incoming));
    return {gains.outgoing*scale,gains.incoming*scale};
}
}

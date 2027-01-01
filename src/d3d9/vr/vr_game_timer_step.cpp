#include <algorithm>
#include <cmath>

#include "vr_game_timer_step.h"

namespace dxvk {

  void VrDisplayClock::sample(double ms) {
    if (!(ms>=4.0 && ms<=33.34)) { *this={}; return; }
    if (std::abs(period-ms)>.02) debt=0;
    period=ms;
    fresh=true;
  }

  double VrDisplayClock::step(double realMs) {
    if (!fresh || !(realMs>=.25*period && realMs<1.8*period)) {
      *this={};
      return vrGameTimerStepMs(realMs);
    }
    fresh=false;
    debt+=realMs-period;
    // Sustained overload must not slow game time. Catch up after a
    // missed interval, then lock again without accumulating clock drift.
    double adjust=std::abs(debt)>.85*period ? debt : std::clamp(debt*.08,-.05*period,.05*period);
    double result=vrGameTimerStepMs(period+adjust);
    debt-=result-period;
    return result;
  }

  double vrGameTimerStepMs(double realMs) {
    return std::clamp(realMs, VrGameTimerMinStepMs, VrGameTimerMaxStepMs);
  }


  float vrHavokMaxStep(double stepMs, float settingSeconds) {
    float stepSeconds = float(stepMs / 1000.0);
    return stepSeconds < settingSeconds ? stepSeconds : settingSeconds;
  }

}

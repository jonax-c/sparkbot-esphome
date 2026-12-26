#include "../../components/sparkbot_head/sparkbot_battery.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main() {
  using namespace sparkbot::battery;
  assert(std::fabs(voltage(1.85f,2.0f)-3.7f)<1e-5f);
  assert(std::fabs(percentage(3.75f)-50.0f)<1e-3f);
  assert(percentage(3.30f)==0);
  assert(percentage(4.20f)>99.99f);
  assert(percentage(4.35f)==100);
  assert(percentage(2.6f)==0);
  assert(std::isnan(voltage(0.0f,2.0f)));
  assert(std::isnan(voltage(NAN,2.0f)));
  assert(std::isnan(voltage(2.3f,2.0f)));
  assert(std::isnan(voltage(1.8f,-1.0f)));
  assert(std::isnan(percentage(NAN)));
  for(int i=250;i<444;++i) {
    assert(percentage((i+1)/100.0f)>=percentage(i/100.0f));
  }
  std::cout << "PASS: battery ADC scale, 0–100% clamp, monotonic estimate and invalid states\n";
}

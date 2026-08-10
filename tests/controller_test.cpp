#include <cassert>
#include <iostream>

#include "../arduino/AutoFillController/WaterController.h"

int main() {
  WaterController controller({3000, 750, 10000});
  controller.begin(false, 0);
  assert(!controller.valveOpen());

  controller.update(false, false, 2999);
  assert(controller.state() == FillState::BOOT_SAFE);
  controller.update(false, false, 3000);
  assert(controller.state() == FillState::FILLING);
  assert(controller.valveOpen());

  controller.update(true, false, 3500);
  assert(controller.valveOpen());  // A short splash must not stop filling.
  controller.update(true, false, 4250);
  assert(controller.state() == FillState::IDLE_FULL);
  assert(!controller.valveOpen());

  controller.update(false, false, 5000);
  controller.update(false, false, 5750);
  assert(controller.state() == FillState::FILLING);
  controller.update(false, false, 15750);
  assert(controller.state() == FillState::LOCKOUT_TIMEOUT);
  assert(!controller.valveOpen());

  controller.update(false, true, 16000);
  assert(controller.state() == FillState::FILLING);
  controller.update(false, false, 26000);
  assert(controller.state() == FillState::LOCKOUT_TIMEOUT);

  std::cout << "controller state tests passed\n";
  return 0;
}

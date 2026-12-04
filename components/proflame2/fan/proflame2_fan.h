#pragma once

#include "esphome/core/component.h"
#include "esphome/components/fan/fan.h"
#include "esphome/components/proflame2/proflame2.h"

namespace esphome::proflame2 {

class Proflame2Fan final : public Component, public fan::Fan, public Proflame2Child {
 public:
  Proflame2Fan() : Proflame2Child(Proflame2Function::PROFLAME2_FUNCTION_COMFORT_FAN) {}
  void setup() override;
  void dump_config() override;
  void on_state_changed() override;

  fan::FanTraits get_traits() override { return fan::FanTraits(false, true, false, PROFLAME2_MAX_LEVEL); }

 protected:
  void control(const fan::FanCall &call) override;
};

}  // namespace esphome::proflame2

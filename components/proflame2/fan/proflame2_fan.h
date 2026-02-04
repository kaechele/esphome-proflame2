#pragma once

#include "esphome/core/component.h"
#include "esphome/components/proflame2/proflame2.h"
#include "esphome/components/fan/fan.h"

static const int PROFLAME2_FAN_SPEED_COUNT = 6;

namespace esphome {
namespace proflame2 {
class Proflame2Fan : public Component, public Parented<Proflame2>, public fan::Fan {
 public:
  void setup() override;
  void dump_config() override;

  fan::FanTraits get_traits() override { return fan::FanTraits(false, true, false, PROFLAME2_FAN_SPEED_COUNT); };

 protected:
  void control(const fan::FanCall &call) override;
};
}  // namespace proflame2
}  // namespace esphome

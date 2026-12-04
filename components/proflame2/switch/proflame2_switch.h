#pragma once

#include "esphome/core/component.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/proflame2/proflame2.h"

namespace esphome::proflame2 {

class Proflame2Switch final : public switch_::Switch, public Component, public Proflame2Child {
 public:
  explicit Proflame2Switch(Proflame2Function function) : Proflame2Child(function) {}
  void setup() override;
  void dump_config() override;
  void on_state_changed() override;

 protected:
  void write_state(bool state) override;
};

}  // namespace esphome::proflame2

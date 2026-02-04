#pragma once

#include "esphome/components/switch/switch.h"
#include "esphome/components/proflame2/proflame2.h"

namespace esphome {
namespace proflame2 {

class Proflame2Switch : public switch_::Switch, public Component, public Parented<Proflame2> {
 public:
  Proflame2Switch(Proflame2Function function) { this->function_ = function; };
  void setup() override;
  void dump_config() override;
  void write_state(bool state) override;

 protected:
  Proflame2Function function_;
};

class Proflame2AuxSwitch : public Proflame2Switch {
 public:
  Proflame2AuxSwitch() : Proflame2Switch(Proflame2Function::AUX) {}
};

class Proflame2PilotLightSwitch : public Proflame2Switch {
 public:
  Proflame2PilotLightSwitch() : Proflame2Switch(Proflame2Function::PILOT_LIGHT) {}
};

class Proflame2SplitFlowSwitch : public Proflame2Switch {
 public:
  Proflame2SplitFlowSwitch() : Proflame2Switch(Proflame2Function::SPLIT_FLOW) {}
};

}  // namespace proflame2
}  // namespace esphome

//
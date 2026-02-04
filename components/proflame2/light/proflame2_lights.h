#pragma once

#include "esphome/core/component.h"
#include "esphome/components/light/light_output.h"
#include "esphome/components/proflame2/proflame2.h"

namespace esphome {
namespace proflame2 {

class Proflame2BaseLight : public light::LightOutput, public Component, public Parented<Proflame2> {
 public:
  Proflame2BaseLight(Proflame2Function function) { this->function_ = function; };
  void setup() override;
  void dump_config() override;

  light::LightTraits get_traits() override {
    auto traits = light::LightTraits();
    traits.set_supported_color_modes({light::ColorMode::BRIGHTNESS});
    return traits;
  }

  void setup_state(light::LightState *state) override { state_ = state; };
  void write_state(light::LightState *state) override;

 protected:
  Proflame2Function function_;
  light::LightState *state_{nullptr};
  uint8_t brightness_{0};
};

class Proflame2Light : public Proflame2BaseLight {
 public:
  Proflame2Light() : Proflame2BaseLight(Proflame2Function::LIGHT) {}
};

class Proflame2Flame : public Proflame2BaseLight {
 public:
  Proflame2Flame() : Proflame2BaseLight(Proflame2Function::FLAME) {}
};

}  // namespace proflame2
}  // namespace esphome

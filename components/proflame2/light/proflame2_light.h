#pragma once

#include "esphome/core/component.h"
#include "esphome/components/light/light_output.h"
#include "esphome/components/light/light_state.h"
#include "esphome/components/proflame2/proflame2.h"

namespace esphome::proflame2 {

/// The night light or the flame, both of which have levels 0 to PROFLAME2_MAX_LEVEL.
class Proflame2Light final : public light::LightOutput, public Component, public Proflame2Child {
 public:
  explicit Proflame2Light(Proflame2Function function) : Proflame2Child(function) {}
  void setup() override;
  void dump_config() override;
  void on_state_changed() override;

  light::LightTraits get_traits() override {
    auto traits = light::LightTraits();
    traits.set_supported_color_modes({light::ColorMode::BRIGHTNESS});
    return traits;
  }

  void setup_state(light::LightState *state) override { this->state_ = state; }
  void write_state(light::LightState *state) override;

 protected:
  bool is_flame_() const { return this->function_ == Proflame2Function::PROFLAME2_FUNCTION_FLAME; }
  uint8_t get_level_() const;
  void set_level_(uint8_t level);

  light::LightState *state_{nullptr};
  uint8_t level_{0};
};

}  // namespace esphome::proflame2

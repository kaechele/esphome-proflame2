#include "proflame2_light.h"

#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome::proflame2 {

ESPHOME_LOG_TAG(TAG, "proflame2.light");

void Proflame2Light::setup() { this->on_state_changed(); }

void Proflame2Light::dump_config() {
  ESP_LOGCONFIG(TAG, "Proflame 2 %s:", LOG_STR_ARG(Proflame2::function_to_string(this->function_)));
}

uint8_t Proflame2Light::get_level_() const {
  return this->is_flame_() ? this->parent_->get_flame_height() : this->parent_->get_light_brightness();
}

void Proflame2Light::set_level_(uint8_t level) {
  if (this->is_flame_()) {
    this->parent_->set_flame_height(level);
  } else {
    this->parent_->set_light_brightness(level);
  }
}

void Proflame2Light::on_state_changed() {
  const uint8_t level = this->get_level_();

  auto call = this->state_->make_call();
  if (level == 0) {
    this->level_ = 0;
    call.set_state(false);
    call.set_brightness(0);
    call.perform();
    return;
  }

  if (level == this->level_) {
    return;
  }
  this->level_ = level;

  const float brightness = remap<float, uint8_t>(level, 0, PROFLAME2_MAX_LEVEL, 0.0f, 1.0f);
  ESP_LOGV(TAG, "%s: Received state update: Level=%u, ESPHome Value=%f",
           LOG_STR_ARG(Proflame2::function_to_string(this->function_)), level, brightness);
  call.set_state(this->parent_->is_on());  // Flame or light can only be on if the fireplace itself is on
  call.set_brightness(brightness);
  call.perform();
}

void Proflame2Light::write_state(light::LightState *state) {
  float brightness;
  state->current_values_as_brightness(&brightness);

  // Map ESPHome's 0.0-1.0 onto the Proflame 2 levels, where only 0.0 means off
  uint8_t level = 0;
  if (brightness != 0.0f)
    level = remap<uint8_t, float>(brightness, 0.0f, 1.0f, 1, PROFLAME2_MAX_LEVEL);

  if (level == this->level_)
    return;
  this->level_ = level;

  ESP_LOGV(TAG, "%s: Writing state: Level=%u, ESPHome Value=%f",
           LOG_STR_ARG(Proflame2::function_to_string(this->function_)), level, brightness);
  this->set_level_(level);
}

}  // namespace esphome::proflame2

#include "esphome/core/log.h"
#include "proflame2_fan.h"
#include <cstdint>

namespace esphome {
namespace proflame2 {

static const char *const TAG = "proflame2.fan";

void Proflame2Fan::setup() {
  ESP_LOGV(TAG, "Setting up Proflame 2 fan");
  this->parent_->register_listener(Proflame2Function::COMFORT_FAN, [this](Proflame2State *state) {
    uint8_t fan_speed = this->parent_->get_comfort_fan_speed();
    ESP_LOGV(TAG, "IFC reported fan speed is: %d", fan_speed);
    this->speed = fan_speed;
    this->state = fan_speed > 0;
    this->publish_state();
  });
}

void Proflame2Fan::dump_config() { LOG_FAN(TAG, "Proflame 2 fan", this); }

void Proflame2Fan::control(const fan::FanCall &call) {
  if (call.get_speed().has_value())
    this->speed = *call.get_speed();
  if (call.get_state().has_value())
    this->state = *call.get_state();

  uint8_t new_speed = this->state ? this->speed : 0;
  if (new_speed != this->parent_->get_comfort_fan_speed())
    this->parent_->set_comfort_fan_speed(new_speed);
  this->publish_state();
}

}  // namespace proflame2
}  // namespace esphome

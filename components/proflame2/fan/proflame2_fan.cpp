#include "proflame2_fan.h"

#include "esphome/core/log.h"

namespace esphome::proflame2 {

ESPHOME_LOG_TAG(TAG, "proflame2.fan");

void Proflame2Fan::setup() { this->on_state_changed(); }

void Proflame2Fan::dump_config() { LOG_FAN("", "Proflame 2 Fan", this); }

void Proflame2Fan::on_state_changed() {
  const uint8_t fan_speed = this->parent_->get_comfort_fan_speed();
  ESP_LOGV(TAG, "IFC reported fan speed is: %u", fan_speed);
  this->speed = fan_speed;
  this->state = fan_speed > 0;
  this->publish_state();
}

void Proflame2Fan::control(const fan::FanCall &call) {
  if (call.get_speed().has_value())
    this->speed = *call.get_speed();
  if (call.get_state().has_value())
    this->state = *call.get_state();

  const uint8_t new_speed = this->state ? this->speed : 0;
  if (new_speed != this->parent_->get_comfort_fan_speed())
    this->parent_->set_comfort_fan_speed(new_speed);
  this->publish_state();
}

}  // namespace esphome::proflame2

#include "proflame2_switch.h"

#include "esphome/core/log.h"

namespace esphome::proflame2 {

ESPHOME_LOG_TAG(TAG, "proflame2.switch");

void Proflame2Switch::setup() { this->on_state_changed(); }

void Proflame2Switch::dump_config() { LOG_SWITCH("", "Proflame 2 Switch", this); }

void Proflame2Switch::on_state_changed() {
  const bool state_is_on = this->parent_->get_switch_is_on(this->function_);
  ESP_LOGV(TAG, "IFC reported %s switch state is: %s", LOG_STR_ARG(Proflame2::function_to_string(this->function_)),
           ONOFF(state_is_on));
  this->publish_state(state_is_on);
}

void Proflame2Switch::write_state(bool state) {
  if (this->parent_->get_switch_is_on(this->function_) != state) {
    this->parent_->set_switch(this->function_, state);
  }
  this->publish_state(state);
}

}  // namespace esphome::proflame2

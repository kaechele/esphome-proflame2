#include "proflame2_switches.h"
#include "esphome/components/proflame2/proflame2.h"

namespace esphome {
namespace proflame2 {

static const char *const TAG = "proflame2.switch";

void Proflame2Switch::setup() {
  this->parent_->register_listener(this->function_, [this](Proflame2State *state) {
    bool state_is_on = this->parent_->get_switch_is_on(this->function_);
    ESP_LOGV(TAG, "IFC reported %s switch state is: %s", to_string(this->function_).c_str(), ONOFF(state_is_on));
    this->publish_state(state_is_on);
  });
}
void Proflame2Switch::dump_config() { LOG_SWITCH("proflame2", to_string(this->function_).c_str(), this); }
void Proflame2Switch::write_state(bool state) {
  if (this->parent_->get_switch_is_on(this->function_) != state) {
    this->parent_->set_switch(this->function_, state);
  }
  this->publish_state(state);
}

}  // namespace proflame2
}  // namespace esphome

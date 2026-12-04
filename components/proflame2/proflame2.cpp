#include "proflame2.h"

#include <cinttypes>
#include <cstring>

#include "esphome/core/application.h"
#include "esphome/core/progmem.h"

namespace esphome::proflame2 {

ESPHOME_LOG_TAG(TAG, "proflame2");
// Packet messages use their own tag so they can be filtered while debugging
ESPHOME_LOG_TAG(PACKET_TAG, "proflame2.packet");

static constexpr uint32_t COMMAND_DELAY_MS = 50;
static constexpr uint32_t RECEIVE_TIMEOUT_MS = 250;

// Payloads of the 0x16 (control) register. Their bits are not understood, so they are used verbatim.
static constexpr std::array<uint8_t, 3> PKT_CTRL_EXTERNAL{0x00, 0x00, 0x00};
static constexpr std::array<uint8_t, 3> PKT_CTRL_UART{0xc1, 0xa0, 0x00};

// Response headers are request headers XORed with 0xF0, e.g. 0x5D becomes 0xAD
static constexpr uint8_t RESPONSE_MASK = 0xa0;

// Register 0x17 bits that need the power bit to be set (everything but the pilot light)
static constexpr uint8_t POWER_ON_ONLY_FEATURES_MASK = 0x7c;
static constexpr uint8_t CONTINUOUS_PILOT_BIT = 7;

// Indexed by Proflame2Function
PROGMEM_STRING_TABLE(FunctionStrings, "AUX", "COMFORT_FAN", "CONTROL", "FLAME", "LIGHT", "MODE", "PILOT_LIGHT",
                     "SPLIT_FLOW", "UNKNOWN");
// Indexed by Proflame2Mode
PROGMEM_STRING_TABLE(ModeStrings, "OFF", "ON", "THERMOSTAT", "SMART", "UNKNOWN");
// Indexed by Proflame2ControlState
PROGMEM_STRING_TABLE(ControlStateStrings, "Unknown", "UART", "External", "Invalid");
// Indexed by register - 0x16
PROGMEM_STRING_TABLE(RegisterStrings, "CONTROL", "STATE_1", "STATE_2", "UNKNOWN");

static uint8_t register_index(Proflame2Register reg) {
  return static_cast<uint8_t>(reg) - static_cast<uint8_t>(Proflame2Register::PROFLAME2_REGISTER_CONTROL);
}

static uint8_t function_bit(Proflame2Function function) { return 1 << static_cast<uint8_t>(function); }

static const LogString *register_to_string(Proflame2Register reg) {
  return RegisterStrings::get_log_str(register_index(reg));
}

static const LogString *command_type_to_string(Proflame2CommandType type) {
  auto t = static_cast<uint8_t>(type);
  if ((t & 0xf) == 0xd) {
    return (t & RESPONSE_MASK) ? LOG_STR("SET RESPONSE") : LOG_STR("SET REQUEST");
  }
  return (t & RESPONSE_MASK) ? LOG_STR("GET RESPONSE") : LOG_STR("GET REQUEST");
}

static bool is_known_command_type(uint8_t type) {
  switch (static_cast<Proflame2CommandType>(type)) {
    case Proflame2CommandType::PROFLAME2_COMMAND_TYPE_SET:
    case Proflame2CommandType::PROFLAME2_COMMAND_TYPE_GET:
    case Proflame2CommandType::PROFLAME2_COMMAND_TYPE_SET_RESPONSE:
    case Proflame2CommandType::PROFLAME2_COMMAND_TYPE_GET_RESPONSE:
      return true;
    default:
      return false;
  }
}

static Proflame2CommandType expected_response_type(Proflame2CommandType type) {
  return type == Proflame2CommandType::PROFLAME2_COMMAND_TYPE_SET
             ? Proflame2CommandType::PROFLAME2_COMMAND_TYPE_SET_RESPONSE
             : Proflame2CommandType::PROFLAME2_COMMAND_TYPE_GET_RESPONSE;
}

static bool response_matches_command(const Proflame2Command &command, const Proflame2Packet &packet) {
  return command.reg == packet.cmd.reg && expected_response_type(command.type) == packet.cmd.type;
}

// XOR of every byte but the checksum itself
static uint8_t calculate_checksum(const std::array<uint8_t, PROFLAME2_PACKET_SIZE> &raw) {
  return xor_bytes(raw.data(), PROFLAME2_PACKET_SIZE - 1);
}

const LogString *Proflame2::function_to_string(Proflame2Function function) {
  return FunctionStrings::get_log_str(function);
}

void Proflame2::setup() { this->assert_control_(); }

void Proflame2::update() {
  this->poll_state_(Proflame2Register::PROFLAME2_REGISTER_CONTROL);

  if (this->state_.control != Proflame2ControlState::PROFLAME2_CONTROL_STATE_UART) {
    this->assert_control_();
  } else {
    this->poll_states_();
  }
}

void Proflame2::loop() {
  this->read_available([this](uint8_t byte) { this->feed_rx_byte_(byte); });
  this->process_command_queue_();
}

void Proflame2::dump_config() {
  ESP_LOGCONFIG(TAG, "Proflame 2:");
  LOG_UPDATE_INTERVAL(this);
#ifdef USE_BINARY_SENSOR
  LOG_BINARY_SENSOR("  ", "Control State", this->control_state_binary_sensor_);
#endif
}

void Proflame2::dump_state() {
  ESP_LOGI(TAG, "ctrl=%s, mode=%s, pilot=%s, aux=%s, split_flow=%s, light=%u, flame=%u, fan=%u",
           LOG_STR_ARG(ControlStateStrings::get_log_str(this->state_.control)),
           LOG_STR_ARG(ModeStrings::get_log_str(this->state_.state1.mode)),
           TRUEFALSE(this->state_.state1.continuous_pilot_on), TRUEFALSE(this->state_.state2.aux_on),
           TRUEFALSE(this->state_.state2.split_flow_on), this->state_.state1.light_level,
           this->state_.state2.flame_height, this->state_.state2.comfort_fan_speed);
}

void Proflame2::log_packet_(const Proflame2Packet &packet) {
  ESP_LOGVV(PACKET_TAG, "[%02X %02X %02X]: cmd=%s, reg=%s, csum=%02X", packet.cmd.payload[0], packet.cmd.payload[1],
            packet.cmd.payload[2], LOG_STR_ARG(command_type_to_string(packet.cmd.type)),
            LOG_STR_ARG(register_to_string(packet.cmd.reg)), packet.checksum);
}

bool Proflame2::get_switch_is_on(Proflame2Function function) const {
  switch (function) {
    case Proflame2Function::PROFLAME2_FUNCTION_AUX:
      return this->is_on() && this->get_aux_is_on();
    case Proflame2Function::PROFLAME2_FUNCTION_PILOT_LIGHT:
      return this->get_pilot_light();
    case Proflame2Function::PROFLAME2_FUNCTION_SPLIT_FLOW:
      return this->is_on() && this->get_split_flow_is_on();
    default:
      return false;
  }
}

void Proflame2::set_switch(Proflame2Function function, bool on) {
  switch (function) {
    case Proflame2Function::PROFLAME2_FUNCTION_AUX:
      this->set_aux_on(on);
      break;
    case Proflame2Function::PROFLAME2_FUNCTION_PILOT_LIGHT:
      this->enable_continuous_pilot(on);
      break;
    case Proflame2Function::PROFLAME2_FUNCTION_SPLIT_FLOW:
      this->enable_split_flow(on);
      break;
    default:
      break;
  }
}

#ifdef USE_BINARY_SENSOR
void Proflame2::update_control_sensor_() {
  if (this->control_state_binary_sensor_ == nullptr)
    return;
  if (this->state_.control == Proflame2ControlState::PROFLAME2_CONTROL_STATE_UNKNOWN) {
    this->control_state_binary_sensor_->set_has_state(false);
    return;
  }
  this->control_state_binary_sensor_->publish_state(this->state_.control ==
                                                    Proflame2ControlState::PROFLAME2_CONTROL_STATE_UART);
}
#endif

// Receiving

// Collects packets byte by byte. A window that is not a valid packet loses its first byte, so a stray or lost
// byte only costs the packets it overlaps instead of misaligning every packet after it.
void Proflame2::feed_rx_byte_(uint8_t byte) {
  this->rx_buf_[this->rx_len_++] = byte;
  if (this->rx_len_ < PROFLAME2_PACKET_SIZE)
    return;

  if (is_known_command_type(this->rx_buf_[0]) && calculate_checksum(this->rx_buf_) == this->rx_buf_.back()) {
    this->rx_len_ = 0;
    auto packet = bit_cast<Proflame2Packet>(this->rx_buf_);
    this->log_packet_(packet);
    this->received_packet_(packet);
    return;
  }

  ESP_LOGV(PACKET_TAG, "Invalid packet, dropping byte 0x%02X", this->rx_buf_[0]);
  std::memmove(this->rx_buf_.data(), this->rx_buf_.data() + 1, PROFLAME2_PACKET_SIZE - 1);
  this->rx_len_ = PROFLAME2_PACKET_SIZE - 1;
}

// Sending

void Proflame2::send_raw_command_(const Proflame2Command &command) {
  std::array<uint8_t, PROFLAME2_PACKET_SIZE> raw =
      bit_cast<std::array<uint8_t, PROFLAME2_PACKET_SIZE>>(Proflame2Packet{.cmd = command, .checksum = 0});
  raw.back() = calculate_checksum(raw);
  this->last_command_timestamp_ = App.get_loop_component_start_time();
  this->write_array(raw);
  this->flush();
}

void Proflame2::pop_command_() {
  this->command_queue_.pop();
  this->front_in_flight_ = false;
}

void Proflame2::clear_command_queue_() {
  this->command_queue_.clear();
  this->front_in_flight_ = false;
}

void Proflame2::process_command_queue_() {
  if (this->command_queue_.empty()) {
    // Poll only when idle. State changes go first, and stale data cannot arrive just as the state changes.
    for (uint8_t i = 0; i < 3; i++) {
      if (this->poll_pending_ & (1 << i)) {
        this->poll_state_(
            static_cast<Proflame2Register>(static_cast<uint8_t>(Proflame2Register::PROFLAME2_REGISTER_CONTROL) + i),
            true);
      }
    }
    return;
  }

  const uint32_t now = App.get_loop_component_start_time();
  const Proflame2Command &cmd = this->command_queue_.front();
  const bool may_send = now - this->last_command_timestamp_ > COMMAND_DELAY_MS;

  if (!this->front_in_flight_) {
    if (may_send) {
      this->front_in_flight_ = true;
      this->front_sent_at_ = now;
      this->send_raw_command_(cmd);
    }
    return;
  }

  const uint32_t msg_age = now - this->front_sent_at_;
  if (msg_age > RECEIVE_TIMEOUT_MS) {
    ESP_LOGW(TAG, "Command %s(%s) timeout, command discarded", LOG_STR_ARG(command_type_to_string(cmd.type)),
             LOG_STR_ARG(register_to_string(cmd.reg)));
    this->pop_command_();
    return;
  }

  if (may_send) {
    ESP_LOGV(TAG, "Retrying command %s(%s) after delay (message age %" PRIu32 " ms)",
             LOG_STR_ARG(command_type_to_string(cmd.type)), LOG_STR_ARG(register_to_string(cmd.reg)), msg_age);
    this->send_raw_command_(cmd);
  }
}

void Proflame2::send_command_(const Proflame2Command &command) {
  if (!this->command_queue_.push(command)) {
    ESP_LOGW(TAG, "Command queue full, dropping %s(%s)", LOG_STR_ARG(command_type_to_string(command.type)),
             LOG_STR_ARG(register_to_string(command.reg)));
    return;
  }

  this->process_command_queue_();
}

void Proflame2::send_state_() {
  if (this->last_reported_state_ == this->state_) {
    ESP_LOGV(TAG, "State has not changed, no need to send update");
    return;
  }

  auto state = bit_cast<std::array<uint8_t, 3>>(this->state_);

  if (!(state[0] & POWER_ON_ONLY_FEATURES_MASK) && state[1] == 0x00) {
    ESP_LOGV(TAG, "No fireplace feature remains on, setting power state to off");
    state[0] = state[0] & (1 << CONTINUOUS_PILOT_BIT);  // Keep the continuous pilot bit
    this->update_state1_(bit_cast<Proflame2State1>(state[0]));
  }

  if (this->state_.state1 != this->last_reported_state_.state1) {
    this->send_command_({.type = Proflame2CommandType::PROFLAME2_COMMAND_TYPE_SET,
                         .payload = {0x00, bit_cast<uint8_t>(this->state_.state1), 0x00},
                         .reg = Proflame2Register::PROFLAME2_REGISTER_STATE_1});
  }

  if (this->state_.state2 != this->last_reported_state_.state2) {
    this->send_command_({.type = Proflame2CommandType::PROFLAME2_COMMAND_TYPE_SET,
                         .payload = {0x00, bit_cast<uint8_t>(this->state_.state2), 0x00},
                         .reg = Proflame2Register::PROFLAME2_REGISTER_STATE_2});
  }
}

// Polls are batched per cycle: `soon` sends the request now, otherwise it is sent once the queue is idle.
void Proflame2::poll_state_(Proflame2Register reg, bool soon) {
  const uint8_t bit = 1 << register_index(reg);
  if (!soon) {
    this->poll_pending_ |= bit;
    return;
  }
  this->poll_pending_ &= ~bit;
  this->send_command_({.type = Proflame2CommandType::PROFLAME2_COMMAND_TYPE_GET, .payload = {}, .reg = reg});
}

void Proflame2::poll_states_(bool soon) {
  this->poll_state_(Proflame2Register::PROFLAME2_REGISTER_STATE_1, soon);
  this->poll_state_(Proflame2Register::PROFLAME2_REGISTER_STATE_2, soon);
}

void Proflame2::assert_control_() {
  if (this->state_.control == Proflame2ControlState::PROFLAME2_CONTROL_STATE_UART) {
    return;
  }

  this->send_command_({.type = Proflame2CommandType::PROFLAME2_COMMAND_TYPE_SET,
                       .payload = PKT_CTRL_UART,
                       .reg = Proflame2Register::PROFLAME2_REGISTER_CONTROL});
  this->poll_state_(Proflame2Register::PROFLAME2_REGISTER_CONTROL);
}

// Response handling

void Proflame2::flush_children_() {
  for (auto *child : this->children_) {
    if (this->changed_functions_ & function_bit(child->get_function())) {
      child->on_state_changed();
    }
  }
  this->changed_functions_ = 0;
}

void Proflame2::flush_all_children_() {
  for (auto *child : this->children_) {
    child->on_state_changed();
  }
}

void Proflame2::received_packet_(const Proflame2Packet &packet) {
  const bool is_response = (static_cast<uint8_t>(packet.cmd.type) & RESPONSE_MASK) != 0;
  if (!is_response) {
    ESP_LOGVV(PACKET_TAG, "Received Proflame 2 packet that is not a response");
    return;
  }

  if (!this->command_queue_.empty() && response_matches_command(this->command_queue_.front(), packet)) {
    this->pop_command_();  // Our packet was acknowledged, next in line please
    if (packet.cmd.type == Proflame2CommandType::PROFLAME2_COMMAND_TYPE_SET_RESPONSE) {
      // A SET response only echoes the SET payload, even if the SET failed, so it says nothing about the state
      return;
    }
  }

  switch (packet.cmd.reg) {
    case Proflame2Register::PROFLAME2_REGISTER_CONTROL:
      this->handle_control_response_(packet);
      break;
    case Proflame2Register::PROFLAME2_REGISTER_STATE_1:
      this->update_state1_(bit_cast<Proflame2State1>(packet.cmd.payload[1]));
      break;
    case Proflame2Register::PROFLAME2_REGISTER_STATE_2:
      this->update_state2_(bit_cast<Proflame2State2>(packet.cmd.payload[1]));
      break;
    default:
      ESP_LOGVV(PACKET_TAG, "Payload with invalid register");
      break;
  }
  this->last_reported_state_ = this->state_;
  this->flush_children_();
}

// Logs a changed value and marks the function for the next flush. Returns whether the value changed.
bool Proflame2::note_change_(Proflame2Function function, int old_value, int new_value) {
  if (old_value == new_value)
    return false;
  ESP_LOGV(TAG, "Function %s changed from %d to %d", LOG_STR_ARG(function_to_string(function)), old_value, new_value);
  this->changed_functions_ |= function_bit(function);
  return true;
}

bool Proflame2::set_control_state_(Proflame2ControlState control) {
  if (!this->note_change_(Proflame2Function::PROFLAME2_FUNCTION_CONTROL, static_cast<int>(this->state_.control),
                          static_cast<int>(control)))
    return false;
  this->state_.control = control;
  return true;
}

void Proflame2::handle_control_response_(const Proflame2Packet &packet) {
  if (packet.cmd.payload == PKT_CTRL_UART) {
    if (this->set_control_state_(Proflame2ControlState::PROFLAME2_CONTROL_STATE_UART)) {
      ESP_LOGV(TAG, "UART is now in control of the fireplace");
      // Control (re)established; poll all state registers immediately and then establish accurate state
      this->poll_states_(true);

      // If the remote was used last, its previous state may still be set, with the fireplace mode set to OFF.
      // Turning on any function would then bring back all of them, e.g. the flame along with the comfort fan.
      // So everything is set to off, except the pilot light, which is more of a setting than a state.
      this->state_.state1.light_level = 0;
      this->state_.state2.aux_on = false;
      this->state_.state2.comfort_fan_speed = 0;
      this->state_.state2.flame_height = 0;
      this->state_.state2.split_flow_on = false;
      this->flush_all_children_();
    }
  } else if (packet.cmd.payload == PKT_CTRL_EXTERNAL) {
    if (this->set_control_state_(Proflame2ControlState::PROFLAME2_CONTROL_STATE_EXTERNAL)) {
      ESP_LOGW(TAG, "UART is locked out of controlling the fireplace (e.g. by another remote)");
      this->clear_command_queue_();
    }
  }
#ifdef USE_BINARY_SENSOR
  this->update_control_sensor_();
#endif
}

void Proflame2::update_state1_(Proflame2State1 state) {
  auto &current = this->state_.state1;
  this->note_change_(Proflame2Function::PROFLAME2_FUNCTION_PILOT_LIGHT, current.continuous_pilot_on,
                     state.continuous_pilot_on);
  this->note_change_(Proflame2Function::PROFLAME2_FUNCTION_LIGHT, current.light_level, state.light_level);
  this->note_change_(Proflame2Function::PROFLAME2_FUNCTION_MODE, static_cast<int>(current.mode),
                     static_cast<int>(state.mode));
  current = state;
}

void Proflame2::update_state2_(Proflame2State2 state) {
  auto &current = this->state_.state2;
  this->note_change_(Proflame2Function::PROFLAME2_FUNCTION_SPLIT_FLOW, current.split_flow_on, state.split_flow_on);
  this->note_change_(Proflame2Function::PROFLAME2_FUNCTION_COMFORT_FAN, current.comfort_fan_speed,
                     state.comfort_fan_speed);
  this->note_change_(Proflame2Function::PROFLAME2_FUNCTION_AUX, current.aux_on, state.aux_on);
  this->note_change_(Proflame2Function::PROFLAME2_FUNCTION_FLAME, current.flame_height, state.flame_height);
  current = state;
}

}  // namespace esphome::proflame2

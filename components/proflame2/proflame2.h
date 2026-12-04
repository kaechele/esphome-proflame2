#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include "esphome/components/uart/uart.h"

#ifdef USE_BINARY_SENSOR
#include "esphome/components/binary_sensor/binary_sensor.h"
#endif

namespace esphome::proflame2 {

/// Highest level of the night light, flame height and comfort fan (0 is off).
static constexpr uint8_t PROFLAME2_MAX_LEVEL = 6;
static constexpr size_t PROFLAME2_COMMAND_QUEUE_SIZE = 8;
static constexpr size_t PROFLAME2_PACKET_SIZE = 6;

enum class Proflame2Function : uint8_t {
  PROFLAME2_FUNCTION_AUX = 0,
  PROFLAME2_FUNCTION_COMFORT_FAN,
  PROFLAME2_FUNCTION_CONTROL,
  PROFLAME2_FUNCTION_FLAME,
  PROFLAME2_FUNCTION_LIGHT,
  PROFLAME2_FUNCTION_MODE,
  PROFLAME2_FUNCTION_PILOT_LIGHT,
  PROFLAME2_FUNCTION_SPLIT_FLOW,
};

enum class Proflame2CommandType : uint8_t {
  PROFLAME2_COMMAND_TYPE_SET = 0x5D,
  PROFLAME2_COMMAND_TYPE_GET = 0x5E,
  PROFLAME2_COMMAND_TYPE_SET_RESPONSE = 0xAD,
  PROFLAME2_COMMAND_TYPE_GET_RESPONSE = 0xAE,
};

enum class Proflame2Mode : uint8_t {
  PROFLAME2_MODE_OFF = 0,
  PROFLAME2_MODE_ON = 1,
  PROFLAME2_MODE_THERMOSTAT = 2,
  PROFLAME2_MODE_SMART = 3,
};

enum class Proflame2Register : uint8_t {
  PROFLAME2_REGISTER_CONTROL = 0x16,
  PROFLAME2_REGISTER_STATE_1 = 0x17,
  PROFLAME2_REGISTER_STATE_2 = 0x18,
};

enum class Proflame2ControlState : uint8_t {
  PROFLAME2_CONTROL_STATE_UNKNOWN = 0x00,
  PROFLAME2_CONTROL_STATE_UART,      // UART client has control.
  PROFLAME2_CONTROL_STATE_EXTERNAL,  // Another remote has control.
};

struct Proflame2Command {
  Proflame2CommandType type;
  std::array<uint8_t, 3> payload;
  Proflame2Register reg;
};

struct Proflame2Packet {
  Proflame2Command cmd;
  uint8_t checksum;
};
static_assert(sizeof(Proflame2Packet) == PROFLAME2_PACKET_SIZE, "Proflame2Packet must match the wire format");

// Register 0x17
struct Proflame2State1 {
  // Needs to be at least ON for the fireplace to accept some commands
  Proflame2Mode mode : 4 = Proflame2Mode::PROFLAME2_MODE_OFF;
  uint8_t light_level : 3 = 0;           // 0 is off
  bool continuous_pilot_on : 1 = false;  // Intermittent pilot is used when off
  auto operator<=>(const Proflame2State1 &) const = default;
};

// Register 0x18
struct Proflame2State2 {
  uint8_t flame_height : 3 = 0;  // 0 is off
  bool aux_on : 1 = false;
  uint8_t comfort_fan_speed : 3 = 0;  // 0 is off
  bool split_flow_on : 1 = false;     // Secondary burner
  auto operator<=>(const Proflame2State2 &) const = default;
};

struct Proflame2State {
  Proflame2State1 state1;
  Proflame2State2 state2;
  Proflame2ControlState control = Proflame2ControlState::PROFLAME2_CONTROL_STATE_UNKNOWN;
  auto operator<=>(const Proflame2State &) const = default;
};

class Proflame2;

/// An entity that shows one function of the hub. The hub calls on_state_changed() when that function changes.
class Proflame2Child : public Parented<Proflame2> {
 public:
  explicit Proflame2Child(Proflame2Function function) : function_(function) {}
  Proflame2Function get_function() const { return this->function_; }
  virtual void on_state_changed() = 0;

 protected:
  Proflame2Function function_;
};

class Proflame2 final : public PollingComponent, public uart::UARTDevice {
 public:
  SLOT_LIST(Proflame2Child, children_, register_child, PROFLAME2_CHILD_COUNT)
#ifdef USE_BINARY_SENSOR
  SUB_BINARY_SENSOR(control_state)
#endif

 public:
  void setup() override;
  void update() override;
  void loop() override;
  void dump_config() override;

  static const LogString *function_to_string(Proflame2Function function);

  void dump_state();

  void set_light_brightness(uint8_t brightness) {
    this->ensure_on();
    this->state_.state1.light_level = std::min(brightness, PROFLAME2_MAX_LEVEL);
    this->send_state_();
  }
  uint8_t get_light_brightness() const { return this->state_.state1.light_level; }
  void enable_continuous_pilot(bool on) {
    this->state_.state1.continuous_pilot_on = on;
    this->send_state_();
  }
  bool get_pilot_light() const { return this->state_.state1.continuous_pilot_on; }
  void set_aux_on(bool on) {
    this->ensure_on();
    this->state_.state2.aux_on = on;
    this->send_state_();
  }
  bool get_aux_is_on() const { return this->state_.state2.aux_on; }
  void set_comfort_fan_speed(uint8_t speed) {
    this->ensure_on();
    this->state_.state2.comfort_fan_speed = std::min(speed, PROFLAME2_MAX_LEVEL);
    this->send_state_();
  }
  uint8_t get_comfort_fan_speed() const { return this->state_.state2.comfort_fan_speed; }
  void set_flame_height(uint8_t height) {
    this->ensure_on();
    this->state_.state2.flame_height = std::min(height, PROFLAME2_MAX_LEVEL);
    this->send_state_();
  }
  uint8_t get_flame_height() const { return this->state_.state2.flame_height; }
  void enable_split_flow(bool on) {
    this->ensure_on();
    this->state_.state2.split_flow_on = on;
    this->send_state_();
  }
  bool get_split_flow_is_on() const { return this->state_.state2.split_flow_on; }

  bool get_switch_is_on(Proflame2Function function) const;
  void set_switch(Proflame2Function function, bool on);

  Proflame2Mode get_mode() const { return this->state_.state1.mode; }
  void ensure_on() { this->state_.state1.mode = std::max(this->state_.state1.mode, Proflame2Mode::PROFLAME2_MODE_ON); }
  bool is_on() const { return this->state_.state1.mode >= Proflame2Mode::PROFLAME2_MODE_ON; }

 protected:
  void feed_rx_byte_(uint8_t byte);
  void log_packet_(const Proflame2Packet &packet);
  void send_raw_command_(const Proflame2Command &command);
  void pop_command_();
  void clear_command_queue_();
  void process_command_queue_();
  void send_command_(const Proflame2Command &command);
  void send_state_();
  void poll_state_(Proflame2Register reg, bool soon = false);
  void poll_states_(bool soon = false);
  void assert_control_();
#ifdef USE_BINARY_SENSOR
  void update_control_sensor_();
#endif

  void flush_children_();
  void flush_all_children_();
  void received_packet_(const Proflame2Packet &packet);
  bool note_change_(Proflame2Function function, int old_value, int new_value);
  bool set_control_state_(Proflame2ControlState control);
  void handle_control_response_(const Proflame2Packet &packet);
  void update_state1_(Proflame2State1 state);
  void update_state2_(Proflame2State2 state);

  StaticRingBuffer<Proflame2Command, PROFLAME2_COMMAND_QUEUE_SIZE> command_queue_;
  uint32_t last_command_timestamp_{0};
  uint32_t front_sent_at_{0};  // When the command at the front of the queue was first sent
  Proflame2State state_;
  Proflame2State last_reported_state_;
  std::array<uint8_t, PROFLAME2_PACKET_SIZE> rx_buf_{};
  uint8_t rx_len_{0};
  uint8_t changed_functions_{0};  // Bit per Proflame2Function
  uint8_t poll_pending_{0};       // Bit per register, counted from the control register
  bool front_in_flight_{false};
};

}  // namespace esphome::proflame2

#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Proflame2State {
  bool ctrl_state;

  bool power_on;
  uint8_t thermostat_mode;
  uint8_t light_level;
  bool pilot_light;

  uint8_t flame_height;
  bool aux_on;
  uint8_t comfort_fan_speed;
  bool split_flow;
};

typedef struct {
  uart_dev_t uart0;
  struct Proflame2State *state;
  struct Proflame2State *attr_state;
  struct Proflame2State *prev_attr_state;
  uint32_t attr_flame_height;
  uint32_t attr_ctrl_state;
  uint32_t attr_power_on;
  uint32_t attr_thermostat_mode;
  uint32_t attr_light_level;
  uint32_t attr_pilot_light;
  uint32_t attr_comfort_fan_speed;
  uint32_t attr_aux_on;
  uint32_t attr_split_flow;
} chip_state_t;

enum MsgType {
  SET = 0x5D,
  GET = 0x5E,
  SET_ACK = 0xAF,
  GET_ACK = 0xAE,
};

enum PacketType {
  CTRL_PACKET = 0x16,
  STATE1_PACKET = 0x17,
  STATE2_PACKET = 0x18,
};

#define PACKET_SIZE 6

static uint8_t rx_buf[6];
static uint8_t tx_buf[6];

static uint8_t rx_bytes = 0;

static void on_uart_rx_data(void *user_data, uint8_t byte);
static void on_uart_write_done(void *user_data);

void chip_init(void) {
  chip_state_t *chip = malloc(sizeof(chip_state_t));

  const uart_config_t uart_config = {
      .tx = pin_init("TX", INPUT_PULLUP),
      .rx = pin_init("RX", INPUT),
      .baud_rate = 9600,
      .rx_data = on_uart_rx_data,
      .write_done = on_uart_write_done,
      .user_data = chip,
  };
  chip->uart0 = uart_init(&uart_config);

  chip->attr_ctrl_state = attr_init("controlState", 1);

  // State 1 (0x17)
  chip->attr_power_on = attr_init("powerOn", 0);
  chip->attr_thermostat_mode = attr_init("thermostatMode", 0);
  chip->attr_light_level = attr_init("lightLevel", 0);
  chip->attr_pilot_light = attr_init("pilotLight", 0);

  // State 2 (0x18)
  chip->attr_flame_height = attr_init("flameHeight", 0);
  chip->attr_aux_on = attr_init("auxOn", 0);
  chip->attr_comfort_fan_speed = attr_init("comfortFanSpeed", 0);
  chip->attr_split_flow = attr_init("splitFlow", 0);

  chip->state = malloc(sizeof(struct Proflame2State));
  chip->prev_attr_state = malloc(sizeof(struct Proflame2State));
  memset(chip->state, 0, sizeof(struct Proflame2State));
  memset(chip->attr_state, 0, sizeof(struct Proflame2State));
  memset(chip->prev_attr_state, 0, sizeof(struct Proflame2State));
  chip->state->ctrl_state = attr_read(chip->attr_ctrl_state);
  chip->prev_attr_state->ctrl_state = chip->state->ctrl_state;
  printf("** [ Proflame2 UART    ] UART Chip initialized!\n");
}

static void update_state_if_attr_changed(chip_state_t *chip) {
  struct Proflame2State *state = chip->state;
  struct Proflame2State *prev_attr_state = chip->prev_attr_state;

// Helper macro to update state if changed
#define UPDATE_IF_CHANGED(field, attr) \
  do { \
    typeof(state->field) new_val = (typeof(state->field)) attr_read(chip->attr); \
    if (new_val != prev_attr_state->field) { \
      printf("** [ Attribute Change  ] %s changed: %d -> %d\n", #field, state->field, new_val); \
      state->field = new_val; \
      prev_attr_state->field = new_val; \
    } \
  } while (0)

  UPDATE_IF_CHANGED(ctrl_state, attr_ctrl_state);
  UPDATE_IF_CHANGED(power_on, attr_power_on);
  UPDATE_IF_CHANGED(thermostat_mode, attr_thermostat_mode);
  UPDATE_IF_CHANGED(light_level, attr_light_level);
  UPDATE_IF_CHANGED(pilot_light, attr_pilot_light);
  UPDATE_IF_CHANGED(flame_height, attr_flame_height);
  UPDATE_IF_CHANGED(aux_on, attr_aux_on);
  UPDATE_IF_CHANGED(comfort_fan_speed, attr_comfort_fan_speed);
  UPDATE_IF_CHANGED(split_flow, attr_split_flow);

#undef UPDATE_IF_CHANGED
}

static uint8_t calc_checksum(const uint8_t *packet) {
  uint8_t checksum = 0;
  // Entire packet minus the checksum byte
  for (uint8_t i = 0; i < 5; i++) {
    checksum ^= packet[i];
  }

  return checksum;
}

static void print_packet(uint8_t *packet, const char *direction) {
  printf("%s [ ", direction);
  for (int i = 0; i < PACKET_SIZE; i++) {
    printf("%02x ", packet[i]);
  }
  printf("] ");
}

static void process_packet(chip_state_t *chip, uint8_t *packet) {
  // Update state based on attributes (i.e. UI controls)
  update_state_if_attr_changed(chip);

  print_packet(rx_buf, "<-");

  enum PacketType packet_type = packet[4];
  bool is_set = (packet[0] == SET);
  const char *action = is_set ? "SET" : "GET";

  switch (packet_type) {
    case CTRL_PACKET:
      printf("RECV ctrl   %s ", action);
      if (packet[1] == 0x00 && packet[2] == 0x00 && packet[3] == 0x00) {
        if (is_set) {
          printf("| requested: EXTERNAL, current is %s\n", chip->state->ctrl_state == 1 ? "UART" : "EXTERNAL");
        } else {
          printf("|   queried: state, current is %s\n", chip->state->ctrl_state == 1 ? "UART" : "EXTERNAL");
        }
      } else if (packet[1] == 0xc1 && packet[2] == 0xa0 && packet[3] == 0x00) {
        printf("| requested: UART, current is %s\n", chip->state->ctrl_state == 1 ? "UART" : "EXTERNAL");
      } else {
        printf("| unknown control state packet %02x %02x %02x\n", packet[1], packet[2], packet[3]);
      }
      break;
    case STATE1_PACKET:
      printf("RECV state1 %s ", action);
      if (is_set) {
        chip->state->power_on = (rx_buf[2] & 1);
        chip->state->thermostat_mode = (rx_buf[2] >> 1) & 2;
        chip->state->light_level = (rx_buf[2] >> 4) & 7;
        chip->state->pilot_light = (rx_buf[2] >> 7) & 1;
      }
      printf("|   current: power_on=%d, thermostat_mode=%d, light_level=%d, pilot_light=%d\n", chip->state->power_on,
             chip->state->thermostat_mode, chip->state->light_level, chip->state->pilot_light);
      break;

    case STATE2_PACKET:
      printf("RECV state2 %s ", action);
      if (is_set) {
        chip->state->flame_height = rx_buf[2] & 7;
        chip->state->aux_on = (rx_buf[2] >> 3) & 1;
        chip->state->comfort_fan_speed = (rx_buf[2] >> 4) & 7;
        chip->state->split_flow = (rx_buf[2] >> 7) & 1;
      }
      printf("|   current: flame_height=%d, aux_on=%d, comfort_fan_speed=%d, split_flow_on=%d\n",
             chip->state->flame_height, chip->state->aux_on, chip->state->comfort_fan_speed, chip->state->split_flow);
      break;
  }
}

static bool send_packet(chip_state_t *chip, uint8_t *rx_buf) {
  memcpy(tx_buf, rx_buf, sizeof(tx_buf));
  // Prepare the packet
  tx_buf[0] = rx_buf[0] ^ 0xF0;  // Header byte, XORd with 0xF0 makes the response header

  // SET packets just parrot back the received values in their ACKs
  if (rx_buf[0] != SET) {
    tx_buf[1] = 0x0;
    tx_buf[3] = 0x0;
    switch (rx_buf[4]) {
      case CTRL_PACKET:
        if (chip->state->ctrl_state == 0) {
          tx_buf[2] = 0x0;
        } else {
          tx_buf[1] = 0xc1;
          tx_buf[2] = 0xa0;
        }
        break;
      case STATE1_PACKET:
        tx_buf[2] = (chip->state->pilot_light << 7) | (chip->state->light_level << 4) |
                    (chip->state->thermostat_mode << 1) | chip->state->power_on;
        break;
      case STATE2_PACKET:
        tx_buf[2] = (chip->state->split_flow << 7) | (chip->state->comfort_fan_speed << 4) |
                    (chip->state->aux_on << 3) | chip->state->flame_height;
        break;
      default:
        printf("->! unknown packet type %02x, not sending reply\n", rx_buf[4]);
        return false;  // Unknown packet type, do not send
    }
  }
  tx_buf[5] = calc_checksum(tx_buf);  // Checksum

  // Send the packet over UART
  print_packet(tx_buf, "->");

  char *response_type = (rx_buf[0] == GET) ? "RES" : "ACK";

  switch (rx_buf[4]) {
    case CTRL_PACKET:
      printf("SEND ctrl   %s |   current: %s\n", response_type, chip->state->ctrl_state == 1 ? "UART" : "EXTERNAL");
      break;
    case STATE1_PACKET:
      printf("SEND state1 %s |   current: power_on=%d, thermostat_mode=%d, light_level=%d, pilot_light=%d\n",
             response_type, chip->state->power_on, chip->state->thermostat_mode, chip->state->light_level,
             chip->state->pilot_light);
      break;
    case STATE2_PACKET:
      printf("SEND state2 %s |   current: flame_height=%d, aux_on=%d, comfort_fan_speed=%d, split_flow_on=%d\n",
             response_type, chip->state->flame_height, chip->state->aux_on, chip->state->comfort_fan_speed,
             chip->state->split_flow);
      break;
  }

  if (!uart_write(chip->uart0, tx_buf, sizeof(tx_buf))) {
    printf("->! UART clobbered\n");
    return false;
  }

  return true;
}

static void on_uart_rx_data(void *user_data, uint8_t byte) {
  chip_state_t *chip = (chip_state_t *) user_data;

  // Store the received byte in the rx_buf
  if (rx_bytes < sizeof(rx_buf)) {
    rx_buf[rx_bytes++] = byte;
  }

  if (rx_bytes == sizeof(rx_buf)) {
    uint8_t csum = calc_checksum(rx_buf);
    if (rx_buf[5] == csum) {
      process_packet(chip, rx_buf);
      send_packet(chip, rx_buf);
    } else {
      printf("<- [ ");
      for (int i = 0; i < sizeof(rx_buf); i++) {
        printf("%02x ", rx_buf[i]);
      }
      printf("]! invalid packet checksum=%02X expected=%02X\n", rx_buf[5], csum);
    }
    rx_bytes = 0;
  }
}

static void on_uart_write_done(void *user_data) {}

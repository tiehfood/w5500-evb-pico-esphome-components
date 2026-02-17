
#include "ethernet_component.h"
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include <lwip/dns.h>
#include <Arduino.h>
#include <W5500lwIP.h>
#include <pico/unique_id.h>
#include <cstring>
#define WIZNET_RSTn 20
#define WIZNET_CS   17
#define WIZNET_INT  21
Wiznet5500lwIP eth(WIZNET_CS /* chip select */, SPI, WIZNET_INT /* interrupt */);

// Global MAC address used for both the W5500 driver and ESPHome device identity.
// Lazily initialized from the RP2040's unique board ID, or overridden by user config.
static uint8_t global_mac[6] = {0};
static bool global_mac_initialized = false;

// Derive a deterministic MAC address from the RP2040's unique flash ID.
// This ensures the MAC is stable across reboots.
static void derive_mac_from_board_id(uint8_t *mac) {
  pico_unique_board_id_t board_id;
  pico_get_unique_board_id(&board_id);
  mac[0] = 0x02;  // locally administered, unicast
  mac[1] = board_id.id[0];
  mac[2] = board_id.id[1];
  mac[3] = board_id.id[2];
  mac[4] = board_id.id[3];
  mac[5] = board_id.id[4];
}

static void ensure_mac_initialized() {
  if (!global_mac_initialized) {
    derive_mac_from_board_id(global_mac);
    global_mac_initialized = true;
  }
}

// Override ESPHome's get_mac_address_raw() via the --wrap linker flag.
//
// The --wrap flag (added in __init__.py) redirects all calls to
// esphome::get_mac_address_raw() to this wrapper instead.
//
// Mangled name: _ZN7esphome19get_mac_address_rawEPh
//   _ZN       = nested name
//   7esphome  = namespace "esphome" (7 chars)
//   19get_mac_address_raw = function name (19 chars)
//   E         = end nested
//   Ph        = pointer to unsigned char (uint8_t*)
extern "C" void __wrap__ZN7esphome19get_mac_address_rawEPh(uint8_t *mac) {
  ensure_mac_initialized();
  memcpy(mac, global_mac, 6);
}

namespace esphome {
namespace ethernet {

static const char *const TAG = "ethernet";
static unsigned long last_print_time = 0;

EthernetComponent *global_eth_component;  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

EthernetComponent::EthernetComponent() {
  global_eth_component = this;
}

float EthernetComponent::get_setup_priority() const {
  return esphome::setup_priority::ETHERNET;
}

void EthernetComponent::setup() {
  ESP_LOGCONFIG(TAG, "Setting up W5500 Ethernet...");

  // Set up SPI pinout to match your HW
  SPI.setRX(16);
  SPI.setCS(17);
  SPI.setSCK(18);
  SPI.setTX(19);

  // get the W5500 chip out of reset
  pinMode(WIZNET_RSTn, OUTPUT);
  digitalWrite(WIZNET_RSTn, LOW);
  delayMicroseconds(500);
  digitalWrite(WIZNET_RSTn, HIGH);
  delay(200);

  // Use user-configured MAC if set, otherwise derive from RP2040 board ID
  if (this->has_fixed_mac_) {
    memcpy(global_mac, this->fixed_mac_.data(), 6);
    global_mac_initialized = true;
  } else {
    ensure_mac_initialized();
  }

  ESP_LOGCONFIG(TAG, "MAC address: %02X:%02X:%02X:%02X:%02X:%02X",
    global_mac[0], global_mac[1], global_mac[2], global_mac[3], global_mac[4], global_mac[5]);

  // Start the Ethernet port
  if (!eth.begin(global_mac)) {
    ESP_LOGCONFIG(TAG,"No wired Ethernet hardware detected. Check pinouts, wiring.");
    this->mark_failed();
  }
}

void EthernetComponent::loop() {
  if ((millis() - last_print_time) > 1000) {
    last_print_time = millis();
    ESP_LOGCONFIG(TAG, "Looping W5500 Ethernet...");
    ESP_LOGCONFIG(TAG,
      "W5500 IP address: %s Has link: %d Free Heap %d",
      eth.localIP().toString().c_str(),
      (int) eth.isLinked(),
      rp2040.getFreeHeap()
    );
  }
}

void EthernetComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "W5500 Ethernet config");
}

bool EthernetComponent::is_connected() {
  return eth.connected() && eth.isLinked();
}

const char *EthernetComponent::get_use_address() const { return this->use_address_; }

void EthernetComponent::set_use_address(const char *use_address) { this->use_address_ = use_address; }

network::IPAddresses EthernetComponent::get_ip_addresses() {
  network::IPAddresses addresses;
  addresses[0] = network::IPAddress(eth.localIP());
  return addresses;
}

network::IPAddress EthernetComponent::get_dns_address(uint8_t num) {
  LwIPLock lock;
  const ip_addr_t *dns_ip = dns_getserver(num);
  return dns_ip;
}

}  // namespace ethernet
}  // namespace esphome

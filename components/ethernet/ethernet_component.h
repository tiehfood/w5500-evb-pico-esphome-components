#pragma once

#include "esphome/core/component.h"
#include "esphome/components/network/ip_address.h"

#include <array>
#include <cstdint>

namespace esphome {
namespace ethernet {

class EthernetComponent : public Component {
 public:
  EthernetComponent();
  ~EthernetComponent() = default;
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override;
  bool is_connected();
  network::IPAddresses get_ip_addresses();
  network::IPAddress get_dns_address(uint8_t num);
  const char *get_use_address() const;
  void set_use_address(const char *use_address);
  void set_fixed_mac(const std::array<uint8_t, 6> &mac) { this->fixed_mac_ = mac; this->has_fixed_mac_ = true; }

 private:
  // Stores a pointer to a string literal (static storage duration).
  // ONLY set from Python-generated code with string literals - never dynamic strings.
  const char *use_address_{""};
  // User-configured MAC address. If not set, derived from RP2040 unique board ID.
  std::array<uint8_t, 6> fixed_mac_{};
  bool has_fixed_mac_{false};
};

extern EthernetComponent *global_eth_component;

}  // namespace ethernet
}  // namespace esphome

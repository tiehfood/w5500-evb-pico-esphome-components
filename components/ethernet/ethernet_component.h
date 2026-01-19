#pragma once

#include "esphome/core/component.h"
#include "esphome/components/network/ip_address.h"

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
//  void set_use_address(const std::string &use_address) { this->use_address_ = use_address; }
  const char *get_use_address() const;
  void set_use_address(const char *use_address);

  private:
    // Stores a pointer to a string literal (static storage duration).
    // ONLY set from Python-generated code with string literals - never dynamic strings.
    const char *use_address_{""};
};

extern EthernetComponent *global_eth_component;

}  // namespace am2320
}  // namespace ethernet

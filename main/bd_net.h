// main/bd_net.h - keeps the clock right over Wi-Fi. The radio is on only while the time is being
// fetched (a few seconds) or while a grown-up sets the network up from a phone.
#pragma once

#include "bd_plat.h"

// Reads the saved network. Call after nvs_flash_init() and before the UI starts.
void bd_net_init(void);
bool bd_net_known(void);
// Fetches the time in the background if a network is saved.
void bd_net_sync(void);
bool bd_net_syncing(void);
void bd_net_setup(bool on);
bd_wifi_t   bd_net_state(void);
const char *bd_net_key(void);
bool bd_net_setup_open(void);
// True while the radio may be on: the device must not enter deep sleep.
bool bd_net_active(void);

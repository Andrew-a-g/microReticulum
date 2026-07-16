#pragma once

#if defined(ARDUINO) && defined(BOARD_STATION_G2)

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <LoRaInterface.h>
#include <microReticulum/Interface.h>

#ifndef STATION_G2_OLED_CONTROLLER
#define STATION_G2_OLED_CONTROLLER 1106
#endif

#if STATION_G2_OLED_CONTROLLER == 1106
typedef Adafruit_SH1106G StationG2OLED;
#elif STATION_G2_OLED_CONTROLLER == 1107
typedef Adafruit_SH1107 StationG2OLED;
#else
#error "STATION_G2_OLED_CONTROLLER must be 1106 or 1107"
#endif

class StationG2UI {
public:
	StationG2UI();

	bool begin(const char* role, const RNS::Interface& interface, const LoRaInterface& radio);
	void loop();
	bool ready() const { return _ready; }
	bool take_long_press();

private:
	void poll_button(uint32_t now);
	void render();
	void render_radio_page();
	void render_status_page();

	StationG2OLED _display;
	const char* _role;
	const RNS::Interface* _interface;
	const LoRaInterface* _radio;
	bool _ready;
	bool _button_raw;
	bool _button_stable;
	bool _long_press_latched;
	uint8_t _page;
	uint32_t _last_button_change_ms;
	uint32_t _button_down_ms;
	uint32_t _last_refresh_ms;
};

#endif

#include "StationG2UI.h"

#if defined(ARDUINO) && defined(BOARD_STATION_G2)

#include <Wire.h>
#include <math.h>
#include <stdio.h>

namespace {
static const int OLED_SDA = 5;
static const int OLED_SCL = 6;
static const int OLED_RESET = -1;
static const uint8_t OLED_ADDRESS = 0x3C;
static const int USER_BUTTON = 38;
static const uint32_t REFRESH_INTERVAL_MS = 1000;
static const uint32_t DEBOUNCE_MS = 30;
static const uint32_t LONG_PRESS_MS = 700;
}

StationG2UI::StationG2UI() :
	_display(128, 64, &Wire, OLED_RESET),
	_role("G2"),
	_interface(nullptr),
	_radio(nullptr),
	_ready(false),
	_button_raw(false),
	_button_stable(false),
	_long_press_latched(false),
	_page(0),
	_last_button_change_ms(0),
	_button_down_ms(0),
	_last_refresh_ms(0) {
}

bool StationG2UI::begin(const char* role, const RNS::Interface& interface, const LoRaInterface& radio) {
	_role = role;
	_interface = &interface;
	_radio = &radio;

	pinMode(USER_BUTTON, INPUT_PULLUP);
	Wire.begin(OLED_SDA, OLED_SCL);
	Wire.setClock(400000);

	if (!_display.begin(OLED_ADDRESS, true)) {
		ERROR("Station G2 OLED was not detected at I2C address 0x3C; continuing without display.");
		return false;
	}

	_display.setRotation(0);
	_display.setTextSize(1);
	_display.setTextColor(SH110X_WHITE);
	_display.setTextWrap(false);
	_ready = true;
	render();
	INFOF("Station G2 OLED initialized as SH%d at 0x%02X.", STATION_G2_OLED_CONTROLLER, OLED_ADDRESS);
	return true;
}

bool StationG2UI::take_long_press() {
	const bool pressed = _long_press_latched;
	_long_press_latched = false;
	return pressed;
}

void StationG2UI::poll_button(uint32_t now) {
	const bool raw_pressed = digitalRead(USER_BUTTON) == LOW;
	if (raw_pressed != _button_raw) {
		_button_raw = raw_pressed;
		_last_button_change_ms = now;
	}

	if (_button_raw == _button_stable || (uint32_t)(now - _last_button_change_ms) < DEBOUNCE_MS) {
		return;
	}

	_button_stable = _button_raw;
	if (_button_stable) {
		_button_down_ms = now;
		return;
	}

	const uint32_t held_ms = now - _button_down_ms;
	if (held_ms >= LONG_PRESS_MS) {
		_long_press_latched = true;
	} else {
		_page = (_page + 1) % 2;
		_last_refresh_ms = now - REFRESH_INTERVAL_MS;
	}
}

void StationG2UI::loop() {
	const uint32_t now = millis();
	poll_button(now);
	// Button handling remains available even when the optional OLED is absent.
	if (!_ready) return;
	if ((uint32_t)(now - _last_refresh_ms) < REFRESH_INTERVAL_MS) return;

	_last_refresh_ms = now;
	render();
}

void StationG2UI::render() {
	_display.clearDisplay();
	_display.setCursor(0, 0);
	if (_page == 0) render_radio_page();
	else render_status_page();
	_display.display();
}

void StationG2UI::render_radio_page() {
	const LoRaRadioConfig& config = _radio->radio_config();
	char line[24];

	snprintf(line, sizeof(line), "microRNS %-9.9s", _role);
	_display.println(line);
	snprintf(line, sizeof(line), "%s %s", config.profile_name.c_str(), _interface->online() ? "ONLINE" : "OFFLINE");
	_display.println(line);
	snprintf(line, sizeof(line), "Freq %.3f MHz", config.frequency_mhz);
	_display.println(line);
	snprintf(line, sizeof(line), "BW %.1f kHz", config.bandwidth_khz);
	_display.println(line);
	snprintf(line, sizeof(line), "SF %d  CR 4/%d", config.spreading_factor, config.coding_rate);
	_display.println(line);
	snprintf(line, sizeof(line), "Radio drive %d dBm", config.radio_drive_dbm);
	_display.println(line);
	snprintf(line, sizeof(line), "RSSI offset -%.1f", config.rssi_correction_db);
	_display.println(line);
	_display.println("Short:page Long:act");
}

void StationG2UI::render_status_page() {
	char line[24];
	const float raw_rssi = _radio->raw_rssi();
	const float corrected_rssi = _interface->r_stat_rssi();
	const float snr = _interface->r_stat_snr();

	snprintf(line, sizeof(line), "microRNS %-9.9s", _role);
	_display.println(line);
	snprintf(line, sizeof(line), "Packets R%lu T%lu", (unsigned long)_interface->rx(), (unsigned long)_interface->tx());
	_display.println(line);
	snprintf(line, sizeof(line), "Bytes %lu/%lu", (unsigned long)_interface->rxbytes(), (unsigned long)_interface->txbytes());
	_display.println(line);
	snprintf(line, sizeof(line), "bps %.0f/%.0f", _interface->current_rx_speed(), _interface->current_tx_speed());
	_display.println(line);
	if (isnan(raw_rssi)) _display.println("Raw RSSI ---");
	else {
		snprintf(line, sizeof(line), "Raw RSSI %.1f", raw_rssi);
		_display.println(line);
	}
	if (isnan(corrected_rssi)) _display.println("Ant RSSI ---");
	else {
		snprintf(line, sizeof(line), "Ant RSSI %.1f", corrected_rssi);
		_display.println(line);
	}
	if (isnan(snr)) _display.println("SNR ---");
	else {
		snprintf(line, sizeof(line), "SNR %.1f dB", snr);
		_display.println(line);
	}
	_display.println("Short:page Long:act");
}

#endif

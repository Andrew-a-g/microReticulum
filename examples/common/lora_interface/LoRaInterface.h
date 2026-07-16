#pragma once

#include <microReticulum/Interface.h>
#include <microReticulum/Bytes.h>
#include <microReticulum/Type.h>

#ifdef ARDUINO
#include <SPI.h>
#include <RadioLib.h>
#endif

#include <stdint.h>
#include <string>

#ifndef LORA_PROFILE_NAME
#define LORA_PROFILE_NAME "legacy-915"
#endif
#ifndef LORA_FREQUENCY_MHZ
#define LORA_FREQUENCY_MHZ 915.0f
#endif
#ifndef LORA_BANDWIDTH_KHZ
#define LORA_BANDWIDTH_KHZ 125.0f
#endif
#ifndef LORA_SPREADING_FACTOR
#define LORA_SPREADING_FACTOR 8
#endif
#ifndef LORA_CODING_RATE
#define LORA_CODING_RATE 5
#endif
#ifndef LORA_RADIO_DRIVE_DBM
#define LORA_RADIO_DRIVE_DBM 17
#endif
#ifndef LORA_RSSI_CORRECTION_DB
#define LORA_RSSI_CORRECTION_DB 0.0f
#endif

struct LoRaRadioConfig {
	std::string profile_name;
	float frequency_mhz;
	float bandwidth_khz;
	int spreading_factor;
	int coding_rate;
	int radio_drive_dbm;
	float rssi_correction_db;

	LoRaRadioConfig(
		const char* profile = LORA_PROFILE_NAME,
		float frequency = LORA_FREQUENCY_MHZ,
		float bandwidth = LORA_BANDWIDTH_KHZ,
		int spreading = LORA_SPREADING_FACTOR,
		int coding = LORA_CODING_RATE,
		int drive = LORA_RADIO_DRIVE_DBM,
		float rssi_correction = LORA_RSSI_CORRECTION_DB
	) :
		profile_name(profile),
		frequency_mhz(frequency),
		bandwidth_khz(bandwidth),
		spreading_factor(spreading),
		coding_rate(coding),
		radio_drive_dbm(drive),
		rssi_correction_db(rssi_correction) {}
};

class LoRaInterface : public RNS::InterfaceImpl {

public:
	//z def get_address_for_if(name):
	//z def get_broadcast_for_if(name):

public:
	//p def __init__(self, owner, name, device=None, bindip=None, bindport=None, forwardip=None, forwardport=None):
	LoRaInterface(const char* name = "LoRaInterface", const LoRaRadioConfig& config = LoRaRadioConfig());
	virtual ~LoRaInterface();

	virtual bool start();
	virtual void stop();
	virtual void loop();

	inline const LoRaRadioConfig& radio_config() const { return _config; }
	inline float raw_rssi() const { return _raw_rssi; }
	inline float corrected_rssi(float raw_rssi) const { return raw_rssi - _config.rssi_correction_db; }
	bool radio_config_valid() const;

	//virtual inline std::string toString() const { return "LoRaInterface[" + name() + "]"; }

private:
	virtual bool send_outgoing(const RNS::Bytes& data);
	void on_incoming(const RNS::Bytes& data);

public:
	// Split-packet protocol constants
	static constexpr uint8_t HEADER_SPLIT     = 0x08;  // bit 3: split-packet flag
	static constexpr uint8_t HEADER_SEQ_MASK  = 0x07;  // bits 2:0: sequence number
	static constexpr uint8_t SEQ_UNSET        = 0xFF;  // sentinel: no split in progress
	static constexpr int     LORA_MAX_PAYLOAD = 254;   // 255 - 1 header byte

private:
	//uint8_t buffer[Type::Reticulum::MTU] = {0};
	const uint8_t message_count = 0;
	RNS::Bytes buffer;

	uint8_t _rx_seq     = SEQ_UNSET;  // sequence of split RX in progress
	uint8_t _tx_seq_ctr = 0;          // rolling TX split sequence counter

	const LoRaRadioConfig _config;
	float _raw_rssi = RNS::Type::NaN<float>;

#ifdef ARDUINO
	Module*        _module      = nullptr;
	PhysicalLayer* _radio       = nullptr;
	int            _pa_mode_pin = -1;    // V4 FEM PA mode pin; -1 = not present
#endif

};

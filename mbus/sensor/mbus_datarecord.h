#pragma once

#include "mbus_sensor.h"

namespace esphome
{
	namespace mbus
	{

		// variable-length Data Record-specific definitions
		static const uint8_t MBUS_DIF_DATATYPE_MASK = 0x0F;
		static const uint8_t MBUS_DIF_FUNCTION_MASK = 0x30;
		static const uint8_t MBUS_DIF_STORAGE_MASK = 0x40;
		static const uint8_t MBUS_DIF_EXTENSION_MASK = 0x80;

		static const uint8_t MBUS_DIFE_MAX = 10;
		static const uint8_t MBUS_DIFE_EXTENSION_MASK = 0X80;
		static const uint8_t MBUS_DIFE_SUBUNIT_MASK = 0X40;
		static const uint8_t MBUS_DIFE_TARIFF_MASK = 0X30;
		static const uint8_t MBUS_DIFE_STORAGE_MASK = 0X0F;
		static const uint8_t MBUS_DIB_VIF_WITHOUT_EXTENSION = 0x7F;

		static const uint8_t MBUS_VIFE_MAX = 11; // VIF + 10 VIFEs
		static const uint8_t MBUS_VIFE_EXTENSION_MASK = 0X80;

		//
		// VARIABLE DATA FLAGS
		//
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_OTHER        = 0x00;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_OIL          = 0x01;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_ELECTRICITY  = 0x02;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_GAS          = 0x03;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_HEAT_OUT     = 0x04;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_STEAM        = 0x05;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_HOT_WATER    = 0x06;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_WATER        = 0x07;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_HEAT_COST    = 0x08;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_COMPR_AIR    = 0x09;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_COOL_OUT     = 0x0A;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_COOL_IN      = 0x0B;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_HEAT_IN      = 0x0C;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_HEAT_COOL    = 0x0D;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_BUS          = 0x0E;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_UNKNOWN      = 0x0F;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_COLD_WATER   = 0x16;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_DUAL_WATER   = 0x17;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_PRESSURE     = 0x18;
		static const uint8_t MBUS_VARIABLE_DATA_MEDIUM_ADC          = 0x19;

		static const uint8_t MBUS_VARIABLE_VIFE_FIRMWARE_VERSION	= 0x0E;
		static const uint8_t MBUS_VARIABLE_VIFE_SOFTWARE_VERSION	= 0x0F;


	} // namespace mbus
} // namespace esphome

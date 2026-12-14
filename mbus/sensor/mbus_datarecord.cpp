#include "mbus_datarecord.h"
#include "esphome/core/alloc_helpers.h"
#include <string>
#include <cstdarg>
#pragma hdrstop

std::string str_printf(const char *format, ...)
{
	std::va_list args;
	std::string retval;

	va_start(args, format);

	// Bei der Übergabe von 0 als Puffer ermittelt die Funktion
	// nur die Länge des entstehenden Strings.
	retval.resize(std::vsnprintf(0, 0, format, args));

	std::vsnprintf(&retval[0], retval.size() + 1, format, args);
	va_end(args);

	return retval;
}

namespace esphome
{
	namespace mbus
	{

		static const char *const TAG = "mbus.datarecord";

		const char *MbusDIFDatatypeToStr(enum MbusDIFDatatype datatype)
		{
			switch (datatype)
			{
			case MBUS_NO_DATA:
				return "MBUS_NO_DATA";
				break;
			case MBUS_INT_8BIT:
				return "MBUS_INT_8BIT";
				break;
			case MBUS_INT_16BIT:
				return "MBUS_INT_16BIT";
				break;
			case MBUS_INT_24BIT:
				return "MBUS_INT_24BIT";
				break;
			case MBUS_INT_32BIT:
				return "MBUS_INT_32BIT";
				break;
			case MBUS_INT_48BIT:
				return "MBUS_INT_48BIT";
				break;
			case MBUS_INT_64BIT:
				return "MBUS_INT_64BIT";
				break;
			case MBUS_REAL:
				return "MBUS_REAL";
				break;
			case MBUS_SELECTION:
				return "MBUS_SELECTION";
				break;
			case MBUS_BCD2:
				return "MBUS_BCD2";
				break;
			case MBUS_BCD4:
				return "MBUS_BCD4";
				break;
			case MBUS_BCD6:
				return "MBUS_BCD6";
				break;
			case MBUS_BCD8:
				return "MBUS_BCD8";
				break;
			case MBUS_VARIABLE_LEN:
				return "MBUS_VARIABLE_LEN";
				break;
			case MBUS_BCD12:
				return "MBUS_BCD12";
				break;
			case MBUS_SPECIAL:
				return "MBUS_SPECIAL";
				break;
			default:
				return "Unknown";
				break;
			}
		}

		const char *MbusDIFFunctionToStr(enum MbusDIFFunction function)
		{
			switch (function)
			{
			case MBUS_INSTANT_VALUE:
				return "MBUS_INSTANT_VALUE";
				break;
			case MBUS_MAXIMUM_VALUE:
				return "MBUS_MAXIMUM_VALUE";
				break;
			case MBUS_MINIMUM_VALUE:
				return "MBUS_MINIMUM_VALUE";
				break;
			case MBUS_ERROR_VALUE:
				return "MBUS_ERROR_VALUE";
				break;
			default:
				return "Unknown";
				break;
			}
		}

		std::string mbus_unit_prefix(int exp)
		{
			std::string buf;
			//	float f;

			switch (exp)
			{
			case 0:
				buf = "";
				//			f = 0;
				break;
			case -3:
				buf = "m";
				//			f = 0.001;
				break;
			case -6:
				buf = "my";
				//			f = 0.000001;
				break;
			case 1:
				buf = "10 ";
				//			f = 10;
				break;
			case 2:
				buf = "100 ";
				//			f = 100;
				break;
			case 3:
				buf = "k";
				//			f = 1000;
				break;
			case 4:
				buf = "10 k";
				//			f = 10000;
				break;
			case 5:
				buf = "100 k";
				//			f = 1000000;
				break;
			case 6:
				buf = "M";
				//			f = 1000;
				break;
			case 9:
				buf = "G";
				//			f = 1000000000;
				break;

			default:
				buf = str_sprintf("1e%d ", exp);
			}

			return buf;
		}

		vif_unit MbusVIFUnitToStr(uint8_t vif)
		{
			int n = 0;
			uint8_t neg = 0;
			vif_unit u;
			u.factor = 1.0;
			char t[10];

			switch (vif)
			{
			case 0x00:
			case 0x00 + 1:
			case 0x00 + 2:
			case 0x00 + 3:
			case 0x00 + 4:
			case 0x00 + 5:
			case 0x00 + 6:
			case 0x00 + 7:
				// E000 0nnn Energy 10(nnn-3) Wh
				n = (vif & 0x07) - 3;
				u.type = "Energy";
				u.unit = str_sprintf("%sWh", mbus_unit_prefix(n).c_str());
				u.factor = pow(10.0, n - 3);
				break;
			case 0x08:
			case 0x08 + 1:
			case 0x08 + 2:
			case 0x08 + 3:
			case 0x08 + 4:
			case 0x08 + 5:
			case 0x08 + 6:
			case 0x08 + 7:
				// 0000 1nnn Energy 10(nnn)J (0.001kJ to 10000kJ)
				n = (vif & 0x07);
				u.type = "Energy";
				u.unit = str_sprintf("%sJ", mbus_unit_prefix(n).c_str());
				break;
			case 0x18:
			case 0x18 + 1:
			case 0x18 + 2:
			case 0x18 + 3:
			case 0x18 + 4:
			case 0x18 + 5:
			case 0x18 + 6:
			case 0x18 + 7:
				// E001 1nnn Mass 10(nnn-3) kg 0.001kg to 10000kg
				n = (vif & 0x07);
				u.type = "Mass";
				u.unit = str_sprintf("%s kg", mbus_unit_prefix(n - 3).c_str());
				break;
			case 0x28:
			case 0x28 + 1:
			case 0x28 + 2:
			case 0x28 + 3:
			case 0x28 + 4:
			case 0x28 + 5:
			case 0x28 + 6:
			case 0x28 + 7:
				// E010 1nnn Power 10(nnn-3) W 0.001W to 10000W
				n = (vif & 0x07);
				u.type = "Power";
				u.unit = str_sprintf("%sW", mbus_unit_prefix(n - 3).c_str());
				u.factor = pow(10.0, n - 3);
				break;
			case 0x30:
			case 0x30 + 1:
			case 0x30 + 2:
			case 0x30 + 3:
			case 0x30 + 4:
			case 0x30 + 5:
			case 0x30 + 6:
			case 0x30 + 7:
				// E011 0nnn Power 10(nnn) J/h 0.001kJ/h to 10000kJ/h
				n = (vif & 0x07);
				u.type = "Power";
				u.unit = str_sprintf("%s J/h", mbus_unit_prefix(n).c_str());
				break;
			case 0x10:
			case 0x10 + 1:
			case 0x10 + 2:
			case 0x10 + 3:
			case 0x10 + 4:
			case 0x10 + 5:
			case 0x10 + 6:
			case 0x10 + 7:
				// E001 0nnn Volume 10(nnn-6) m3 0.001l to 10000l
				n = (vif & 0x07);
				u.type = "Volume";
				u.unit = str_sprintf("%s m^3", mbus_unit_prefix(n - 6).c_str());
				u.factor = pow(10.0, n - 6);
				break;
			case 0x38:
			case 0x38 + 1:
			case 0x38 + 2:
			case 0x38 + 3:
			case 0x38 + 4:
			case 0x38 + 5:
			case 0x38 + 6:
			case 0x38 + 7:
				// E011 1nnn Volume Flow 10(nnn-6) m3/h 0.001l/h to 10000l/
				n = (vif & 0x07);
				u.type = "Volume flow";
				u.unit = str_sprintf("%s m^3/h", mbus_unit_prefix(n - 6).c_str());
				u.factor = pow(10.0, n - 6);
				break;
			case 0x40:
			case 0x40 + 1:
			case 0x40 + 2:
			case 0x40 + 3:
			case 0x40 + 4:
			case 0x40 + 5:
			case 0x40 + 6:
			case 0x40 + 7:
				// E100 0nnn Volume Flow ext. 10(nnn-7) m3/min 0.0001l/min to 1000l/min
				n = (vif & 0x07);
				u.type = "Volume flow";
				u.unit = str_sprintf("%s m^3/min", mbus_unit_prefix(n - 7).c_str());
				break;
			case 0x48:
			case 0x48 + 1:
			case 0x48 + 2:
			case 0x48 + 3:
			case 0x48 + 4:
			case 0x48 + 5:
			case 0x48 + 6:
			case 0x48 + 7:
				// E100 1nnn Volume Flow ext. 10(nnn-9) m3/s 0.001ml/s to 10000ml/
				n = (vif & 0x07);
				u.type = "Volume flow";
				u.unit = str_sprintf("%s m^3/s", mbus_unit_prefix(n - 9).c_str());
				break;
			case 0x50:
			case 0x50 + 1:
			case 0x50 + 2:
			case 0x50 + 3:
			case 0x50 + 4:
			case 0x50 + 5:
			case 0x50 + 6:
			case 0x50 + 7:
				// E101 0nnn Mass flow 10(nnn-3) kg/h 0.001kg/h to 10000kg/
				n = (vif & 0x07);
				u.type = "Volume flow";
				u.unit = str_sprintf("%s kg/h", mbus_unit_prefix(n - 3).c_str());
				break;
			case 0x58:
			case 0x58 + 1:
			case 0x58 + 2:
			case 0x58 + 3:
				// E101 10nn Flow Temperature 10(nn-3) °C 0.001°C to 1°C
				n = (vif & 0x03);
				u.type = "Flow temperature";
				u.unit = str_sprintf("%s °C", mbus_unit_prefix(n - 3).c_str());
				u.factor = pow(10.0, n - 3);
				break;
			case 0x5C:
			case 0x5C + 1:
			case 0x5C + 2:
			case 0x5C + 3:
				// E101 11nn Return Temperature 10(nn-3) °C 0.001°C to 1°C
				n = (vif & 0x03);
				u.type = "Return temperature";
				u.unit = str_sprintf("%s °C", mbus_unit_prefix(n - 3).c_str());
				u.factor = pow(10.0, n - 3);
				break;
			case 0x68:
			case 0x68 + 1:
			case 0x68 + 2:
			case 0x68 + 3:
				// E110 10nn Pressure 10(nn-3) bar 1mbar to 1000mbar
				n = (vif & 0x03);
				u.type = "Pressure";
				u.unit = str_sprintf("%s bar", mbus_unit_prefix(n - 3).c_str());
				break;
			case 0x20:
			case 0x20 + 1:
			case 0x20 + 2:
			case 0x20 + 3:
			case 0x24:
			case 0x24 + 1:
			case 0x24 + 2:
			case 0x24 + 3:
			case 0x70:
			case 0x70 + 1:
			case 0x70 + 2:
			case 0x70 + 3:
			case 0x74:
			case 0x74 + 1:
			case 0x74 + 2:
			case 0x74 + 3:
				// E010 00nn On Time
				// nn = 00 seconds
				// nn = 01 minutes
				// nn = 10   hours
				// nn = 11    days
				// E010 01nn Operating Time coded like OnTime
				// E111 00nn Averaging Duration coded like OnTime
				// E111 01nn Actuality Duration coded like OnTime
				if ((vif & 0x7C) == 0x20)
					u.type = "On time";
				else if ((vif & 0x7C) == 0x24)
					u.type = "Operating time";
				else if ((vif & 0x7C) == 0x70)
					u.type = "Averaging Duration";
				else
					u.type = "Actuality Duration";

				switch (vif & 0x03)
				{
				case 0x00:
					u.unit = "(seconds)";
					break;
				case 0x01:
					u.unit = "(minutes)";
					break;
				case 0x02:
					u.unit = "(hours)";
					break;
				case 0x03:
					u.unit = "(days)";
					break;
				}

				// z->operating_unit = vif & 0x03;
				break;
			case 0x6C:
			case 0x6C + 1:
				// E110 110n Time Point
				// n = 0        date
				// n = 1 time & date
				// data type G
				// data type F
				if (vif & 0x1)
					u.type = "Time Point (time & date)";
				else
					u.type = "Time Point (date)";

				// mbus_data_tm_decode(&(z->date), record->value, record->value_size);
				break;
			case 0x60:
			case 0x60 + 1:
			case 0x60 + 2:
			case 0x60 + 3:
				// E110 00nn    Temperature Difference   10(nn-3)K   (mK to  K)
				n = (vif & 0x03);
				u.type = "Temperature difference";
				u.unit = str_sprintf("%s °C", mbus_unit_prefix(n - 3).c_str());
				u.factor = pow(10.0, n - 3);
				break;
			case 0x64:
			case 0x64 + 1:
			case 0x64 + 2:
			case 0x64 + 3:
				// E110 01nn External Temperature 10(nn-3) °C 0.001°C to 1°C
				n = (vif & 0x03);
				u.type = "external difference";
				u.unit = str_sprintf("%s °C", mbus_unit_prefix(n - 3).c_str());
				break;
			case 0x6E:
				// E110 1110 Units for H.C.A. dimensionless
				u.type = "Units for H.C.A.";
				break;
			case 0x6F:
				// E110 1111 Reserved
				u.type = "Reserved";
				break;
			case 0x7C:
				// Custom VIF in the following string: never reached...
				u.type = "Custom VIF";
				break;
			case 0x78:
				// Fabrication No
				u.type = "Fabrication number";
				break;
			case 0x7A:
				// Bus Address
				u.type = "Bus Address";
				break;
			case 0x7D:
				// VIF special char
				u.type = "VIF special char";
				/*if (record->nvife == 1)
				{
					if (record->vife[0] == MBUS_VARIABLE_VIFE_FIRMWARE_VERSION)
						z->firmware_version = record->value[0];

					if (record->vife[0] == MBUS_VARIABLE_VIFE_SOFTWARE_VERSION)
						z->software_version = record->value[0];
				}*/
				break;
			case 0x7F:
			case 0xFF:
				// Manufacturer specific: 7Fh / FF
				u.type = "Manufacturer specific";
				break;
			default:
				u.type = str_sprintf("Unknown unit = 0x%02X", vif);
			}
			return u;
		}

		/* uint8_t MbusSensor::MbusParseDataRecord(uint8_t* tg):
		 *
		 * Parse a variable-length Data Record and render it as a float if possible.
		 * Match parsed attributes to those specified by the sensor instance.
		 *
		 * tg: pointer to the Data Record's DIF
		 *
		 * Returns 0 on error, length of parsed data otherwise.
		 *
		 * On match, sets this->mbus_data_record_parse_result_ and
		 * increments this->mbus_data_record_parse_status_.
		 *
		 * On error, logs error message.
		 * */

		uint8_t MbusSensor::MbusParseDataRecord(uint8_t *tg)
		{
			const char *sensorname = this->get_name().c_str();

			uint8_t pos = 0;

			uint64_t storage = 0;
			uint32_t tariff = 0;
			uint16_t subunit = 0;
			enum MbusDIFFunction function;
			enum MbusDIFDatatype datatype;

			ESP_LOGV(TAG, " %s: DIF: %d", sensorname, tg[pos]);
			// DIF
			bool extension_flag = false;
			if (tg[pos] & MBUS_DIF_EXTENSION_MASK)
				extension_flag = true;
			function = (MbusDIFFunction)(tg[pos] & MBUS_DIF_FUNCTION_MASK);
			datatype = (MbusDIFDatatype)(tg[pos] & MBUS_DIF_DATATYPE_MASK);
			if (tg[pos] & MBUS_DIF_STORAGE_MASK)
				storage = 1;
			pos++;

			// DIFE
			uint8_t dife_count = 0;
			while (extension_flag)
			{
				dife_count++;
				if (dife_count > MBUS_DIFE_MAX)
				{
					ESP_LOGE(TAG, " %s: Too many DIFE fields", sensorname);
					return 0;
				}
				extension_flag = tg[pos] & MBUS_DIFE_EXTENSION_MASK;
				tariff += ((tg[pos] & MBUS_DIFE_TARIFF_MASK) >> 4) << ((dife_count - 1) * 2);
				subunit += ((tg[pos] & MBUS_DIFE_SUBUNIT_MASK) >> 6) << (dife_count - 1);
				storage += (tg[pos] & MBUS_DIFE_STORAGE_MASK) << (((dife_count - 1) * 4) + 1);
				pos++;
			}

			// VIF + VIFE

			/* Due to the complexities involved with multiple coexisting VIF+VIFE schemes and
			 * their possible future extensions, the approach taken is to represent VIF
			 * and the first 7 VIFEs as a single 64-bit integer and ignore the rest. */

			uint64_t vif_vife = 0;
			extension_flag = true;
			uint8_t vife_count = 0;
			uint8_t unit_hex = tg[pos] & MBUS_DIB_VIF_WITHOUT_EXTENSION;
			vif_unit unit = MbusVIFUnitToStr(unit_hex);

			while (extension_flag)
			{
				vife_count++;
				if (vife_count > MBUS_VIFE_MAX)
				{
					ESP_LOGW(TAG, " %s: Too many VIFE fields.", sensorname);
					return 0;
				}
				if (vife_count > 8)
				{
					ESP_LOGW(TAG, " %s: Too many VIFE fields, ignoring.", sensorname);
				}
				else
				{
					vif_vife = vif_vife << 8;
					vif_vife |= (uint64_t)tg[pos];
				}
				extension_flag = tg[pos] & MBUS_VIFE_EXTENSION_MASK;
				pos++;
			}

			// Datatype-dependent value parsing

			float result = 0;
			uint64_t resultint = 0; // intermediate, so no need to do excessive float arithmetric
			uint64_t placevalue = 1;

			switch (datatype)
			{

			default:
				ESP_LOGE(TAG, " %s: Unknown datatype %d", sensorname, datatype);
				return 0;

			case MBUS_NO_DATA:
			case MBUS_SELECTION:
				break;

			case MBUS_SPECIAL:
				ESP_LOGE(TAG, " %s: Unexpected SPECIAL FUNCTION datatype %d", sensorname, datatype);
				return 0;

			case MBUS_VARIABLE_LEN:
				ESP_LOGW(TAG, " %s: VARIABLE LENGTH datatype len = %d, decoding not yet supported.", sensorname, tg[pos]);
				pos++;
				pos += tg[pos - 1];
				break;

			case MBUS_REAL:
				pos += 4;
				ESP_LOGW(TAG, " %s: REAL datatype, decoding not yet supported.", sensorname);
				break;

			case MBUS_INT_64BIT:
				resultint = placevalue * tg[pos];
				pos++;
				placevalue <<= 8;

				resultint |= placevalue * tg[pos];
				pos++;
				placevalue <<= 8;

			case MBUS_INT_48BIT:
				resultint |= placevalue * tg[pos];
				pos++;
				placevalue <<= 8;

				resultint |= placevalue * tg[pos];
				pos++;
				placevalue <<= 8;

			case MBUS_INT_32BIT:
				resultint |= placevalue * tg[pos];
				pos++;
				placevalue <<= 8;

			case MBUS_INT_24BIT:
				resultint |= placevalue * tg[pos];
				pos++;
				placevalue <<= 8;

			case MBUS_INT_16BIT:
				resultint |= placevalue * tg[pos];
				pos++;
				placevalue <<= 8;

			case MBUS_INT_8BIT:
				resultint |= placevalue * tg[pos];
				if (tg[pos] & 0x80) // && datatype <= MBUS_INT_32BIT)
				{
					resultint |= (uint64_t)(0xFFFFFFFFFFFFFFFF * placevalue);
					result = (int64_t)resultint;
				}
				else
				{
					result = (float)resultint;
				}
				pos++;
				break;

			case MBUS_BCD12:
				resultint = placevalue * ((tg[pos] & 0x0f) + (10 * ((tg[pos] >> 4) & 0x0f)));
				pos++;
				placevalue *= 100;

				resultint += placevalue * ((tg[pos] & 0x0f) + (10 * ((tg[pos] >> 4) & 0x0f)));
				pos++;
				placevalue *= 100;

			case MBUS_BCD8:
				resultint += placevalue * ((tg[pos] & 0x0f) + (10 * ((tg[pos] >> 4) & 0x0f)));
				pos++;
				placevalue *= 100;

			case MBUS_BCD6:
				resultint += placevalue * ((tg[pos] & 0x0f) + (10 * ((tg[pos] >> 4) & 0x0f)));
				pos++;
				placevalue *= 100;

			case MBUS_BCD4:
				resultint += placevalue * ((tg[pos] & 0x0f) + (10 * ((tg[pos] >> 4) & 0x0f)));
				pos++;
				placevalue *= 100;

			case MBUS_BCD2:
				resultint += placevalue * ((tg[pos] & 0x0f) + (10 * ((tg[pos] >> 4) & 0x0f)));
				pos++;
				result = (float)resultint;
				break;
			}

			// Comparison of attributes and value update

			ESP_LOGV(TAG, " %s: function: %s, datatype: %s, storage: %lld, tariff: %d, subunit: %d, VIF(E): 0x%llX, value: %lld, result: %f", sensorname,
					 MbusDIFFunctionToStr(function), MbusDIFDatatypeToStr(datatype), storage, tariff, subunit, vif_vife, resultint, result);

			if ((storage == this->mbus_storage_requested_) &&
				(function == this->mbus_function_requested_) &&
				(tariff == this->mbus_tariff_requested_) &&
				(subunit == this->mbus_subunit_requested_) &&
				(vif_vife == this->mbus_vif_vife_requested_))
			{
				ESP_LOGD(TAG, " %s: Match: function: %s, datatype: %s, storage: %lld, tariff: %d, subunit: %d, VIF(E): 0x%llX, data: 0x%llX, value: %lld, result: %f, type: %s, unit: 0x%02X [%s] factor: %f",
					sensorname, MbusDIFFunctionToStr(function), MbusDIFDatatypeToStr(datatype), storage, tariff, subunit, vif_vife, resultint, resultint, result, unit.type.c_str(), unit_hex, unit.unit.c_str(), unit.factor);

				this->mbus_data_record_parse_status_++;
				this->mbus_data_record_parse_result_ = result * unit.factor;
			}

			return pos;
		}

	} // namespace mbus
} // namespace esphome

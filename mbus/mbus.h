#pragma once

#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"

namespace esphome
{
	namespace mbus
	{
		static const uint8_t mbus_max_retries_ = 3;

		// set primary id: 68 06 06 68 73 FE 51 01 7A 01 3E 16

		static const unsigned char *mbus_init1_frame_ = (const unsigned char *)"\x68\x08\x08\x68\x53\xFE\x51\x0F\x00\x00\x00\x5C\x0D\x16";
		static const size_t mbus_init1_frame_len_ = 14;

		static const unsigned char *mbus_init2_frame_ = (const unsigned char *)"\x68\x1B\x1B\x68\x53\xFE\x51\x0F\x00\x00\x00\x59\x20\x25\x29\x2D\x21\x22\x26\x2A\x2E\x23\x27\x2B\x2F\x24\x28\x2C\x30\x71\x80\xA3\x16";
		static const size_t mbus_init2_frame_len_ = 33;


		static const unsigned char *mbus_reset_frame_ = (const unsigned char *)"\x10\x40\xFD\x3D\x16";
		static const size_t mbus_reset_frame_len_ = 5;

		static const unsigned char *mbus_request_frame_raw_ = (const unsigned char *)"\x10\x5B\xFD\x58\x16";
		static const size_t mbus_request_frame_len_ = 5;

		static const unsigned char *mbus_select_frame_raw_ =
			(const unsigned char *)"\x68\x0B\x0B\x68\x73\xFD\x52\x00\x00\x00\x00\x00\x00\x00\x00\x00\x16";
		static const size_t mbus_select_frame_len_ = 17;

		static const uint8_t mbus_ack_ = 0xE5;
		static const uint8_t mbus_long_frame_ = 0x68;
		
		static const uint8_t MBUS_CONTROL_RSP_UD = 0X08;
		static const uint8_t MBUS_CI_RESP_VARIABLE = 0x72;
		static const uint8_t MBUS_STATUS_APP_ERROR = 0x03;
		static const uint8_t MBUS_STATUS_LOW_POWER = 0x04;
		static const uint8_t MBUS_STATUS_PERMANENT_ERROR = 0x08;
		static const uint8_t MBUS_STATUS_TEMPORARY_ERROR = 0x10;

		enum MbusState
		{
			MBUS_STATE_IDLE,
			MBUS_STATE_AWAIT_LOCK,
			MBUS_STATE_INIT,
			MBUS_STATE_BUS_RESET_PRE,
			MBUS_STATE_BUS_RESET,
			MBUS_STATE_BUS_RESET_2,
			MBUS_STATE_AWAIT_SELSCT_SA,
			MBUS_STATE_AWAIT_SELSCT_SA_2,
			MBUS_STATE_REQUEST_DATA,
			MBUS_STATE_AWAIT_HEADER,
			MBUS_STATE_AWAIT_DATA,
			MBUS_STATE_RETRY_WAIT,
			MBUS_STATE_RETRY,
		};
		
		enum Mbus_status
		{
			MBUS_STATUS_NO_CONNECTION,
			MBUS_STATUS_OK,
		};

		class Mbus : public uart::UARTDevice, public PollingComponent
		{
		public:
			void setup() override;

			void loop() override;

			void dump_config() override;

			void update() override;

			float get_setup_priority() const override;

			void set_primary_address(uint8_t primary_address) { this->primary_address = primary_address; }
			void set_secondary_address(uint64_t secondary_address) { this->secondary_address = secondary_address; }
			void set_bus(bool bus) { this->bus = bus; }
			
			uint8_t primary_address;
			uint64_t secondary_address;
			bool bus;

			uint8_t telegram[270];
			uint8_t telegram_count;
			enum Mbus_status mbus_status;

		protected:
			uint32_t mbus_timeout_short_;
			uint32_t mbus_timeout_long_;
			uint32_t mbus_timer_;
			enum MbusState mbus_state_;
			uint8_t mbus_retry_count_;
			uint8_t mbus_init_;
			bool mbus_update_due_;
			uint16_t mbus_telegram_len_;
			uint8_t mbus_select_frame_[mbus_select_frame_len_];
			uint8_t mbus_request_frame_[mbus_request_frame_len_];

			uint8_t mbus_checksum(const uint8_t *data);
		    void mbus_decode_manufacturer_(char* m_str, unsigned char byte1, unsigned char byte2);
		};

	} // namespace mbus
} // namespace esphome

#include "mbus.h"
#include "esphome/core/application.h"
#include "esphome/core/alloc_helpers.h"
#include "esphome/core/log.h"

/*
TODO:
error counter
setze primäre adresse
primäre ID und serial als sensor bzw. text
status/fehlermeldung alstext

*/

namespace esphome
{
	namespace mbus
	{
		static const char *const TAG = "mbus";

		/* ESPHome code guide says "Use of static variables within component/platform
		 *  classes is not permitted, as this is likely to cause problems when multiple
		 *  instances of the component/platform are created".
		 * Here, however, this is the explicit goal: to share mbus_uart_locked_ between
		 * all instances, providing mutually exclusive access to the underlying UART.
		 * This is necessary as communication may take a long time (up to a second or more)
		 * to be completed, so update() of another Mbus instance may be called before the
		 * transaction finishes, causing the transaction to be clobbered.
		 * */
		static uint8_t mbus_uart_locked_;	// primary address which has the lock or 0 if none
		static uint32_t mbus_timer_last_sent_; // last time a request was send
		static const uint32_t mbus_delay_ = 2100;	// delay in ms between two requests in bus operation

		/* calculate checksum for "long-type" mbus frame
		 * */
		uint8_t Mbus::mbus_checksum(const uint8_t *data)
		{
			uint8_t len;
			uint8_t ret;
			if (data[0] != 0x68)
				return 0; // not MBUS_FRAME_TYPE_LONG
			len = data[1] + 6;

			ret = data[4];	// control
			ret += data[5]; // address
			ret += data[6]; // control_information

			for (int i = 7; i <= len - 3; i++)
				ret += data[i]; // payload

			return ret;
		}

		// Generate manufacturer code from 2-byte encoded data
		void Mbus::mbus_decode_manufacturer_(char* m_str, unsigned char byte1, unsigned char byte2)
		{
			uint32_t m_id = (byte2 << 8) + byte1;

			m_str[0] = (char) (((m_id >> 10) & 0x001F) + 64);
			m_str[1] = (char) (((m_id >> 5) & 0x001F) + 64);
			m_str[2] = (char) (((m_id) & 0x001F) + 64);
			m_str[3] = 0;
		}

		void Mbus::setup()
		{
			uint32_t tbit_us;
			// statemachine
			mbus_uart_locked_ = 0;
			this->mbus_state_ = MBUS_STATE_IDLE;
			this->mbus_init_ = 0;
			this->mbus_update_due_ = false;
			this->mbus_status = MBUS_STATUS_NO_CONNECTION;

			// baudrate-dependent timeouts
			tbit_us = 1000000 / this->parent_->get_baud_rate();
			this->mbus_timeout_short_ = ((330 + 11) * tbit_us) / 1000;
			this->mbus_timeout_short_ += 150;
			this->mbus_timeout_long_ = ((330 + 11 + (11 * 512)) * tbit_us) / 1000;
			this->mbus_timeout_long_ += 150;

			// prepare request frame
			for (int i = 0; i <= mbus_request_frame_len_ - 1; i++)
				this->mbus_request_frame_[i] = mbus_request_frame_raw_[i];

			if (this->primary_address != 0xFE)
			{
				// set primary address into request frame
				this->mbus_request_frame_[2] = this->primary_address;
				// calc checksum
				this->mbus_request_frame_[3] = mbus_request_frame_[1] + mbus_request_frame_[2];
			}
			else
			{
				// prepare "select secondary address" frame
				for (int i = 0; i <= mbus_select_frame_len_ - 1; i++)
					this->mbus_select_frame_[i] = mbus_select_frame_raw_[i];

				this->mbus_select_frame_[7] = (uint8_t)(this->secondary_address >> (4 * 8));
				this->mbus_select_frame_[8] = (uint8_t)(this->secondary_address >> (5 * 8));
				this->mbus_select_frame_[9] = (uint8_t)(this->secondary_address >> (6 * 8));
				this->mbus_select_frame_[10] = (uint8_t)(this->secondary_address >> (7 * 8));
				this->mbus_select_frame_[11] = (uint8_t)(this->secondary_address >> (3 * 8));
				this->mbus_select_frame_[12] = (uint8_t)(this->secondary_address >> (2 * 8));
				this->mbus_select_frame_[13] = (uint8_t)(this->secondary_address >> (1 * 8));
				this->mbus_select_frame_[14] = (uint8_t)(this->secondary_address >> (0 * 8));
				this->mbus_select_frame_[15] = mbus_checksum(mbus_select_frame_);
			}

			// signal to sensors
			this->telegram_count = 0;
		}

		void Mbus::loop()
		{
			uint32_t now_;
			bool error = false;
			std::string secondary_address_str;
			std::string s = {""};

			now_ = App.get_loop_component_start_time();

			switch (this->mbus_state_)
			{
			default:
				ESP_LOGE(TAG, "STATEMACHINE IN UNKNOWN STATE, RESETTING");
				this->mbus_state_ = MBUS_STATE_IDLE;
				mbus_uart_locked_ = 0;
				break;

			case MBUS_STATE_IDLE:
				if (this->mbus_update_due_)
				{
					this->mbus_update_due_ = false;
					this->mbus_state_ = MBUS_STATE_AWAIT_LOCK;
					this->mbus_retry_count_ = mbus_max_retries_;
				}
				break;

			// wait until no other mbus instances are using the uart, then locking it for ourselves
			case MBUS_STATE_AWAIT_LOCK:
				if (this->bus)
				{
					if (mbus_uart_locked_)
						break;
						
					mbus_uart_locked_ = this->primary_address;
					ESP_LOGD(TAG, "[%d] Got lock", this->primary_address);
				}
				
				if (this->mbus_init_ < 3)
					this->mbus_state_ = MBUS_STATE_INIT;
				else
					this->mbus_state_ = MBUS_STATE_BUS_RESET_PRE;
					
				this->mbus_timer_ = now_;
				break;

			case MBUS_STATE_INIT:
				// minimum time between requests of different primary ids is 2,1 sec
				if (this->bus && this->mbus_init_ == 0 && (now_ < mbus_timer_last_sent_ + mbus_delay_))
					break;
				// purge rx buffer
				while (this->available())
					this->read_array(this->telegram, 1);

				// send init telegram
				unsigned char frame[mbus_init2_frame_len_];
				uint8_t frame_len;

				switch(mbus_init_)
				{
					case 0:
						memcpy(frame, mbus_init1_frame_, mbus_init1_frame_len_);
						frame_len = mbus_init1_frame_len_;
						break;
					case 1:
						memcpy(frame, mbus_init1_frame_, mbus_init1_frame_len_);
						frame_len = mbus_init1_frame_len_;
						frame[10] = 0x03;
						break;
					case 2:
						memcpy(frame, mbus_init2_frame_, mbus_init2_frame_len_);
						frame_len = mbus_init2_frame_len_;
						break;
				}

				frame[5] = this->primary_address;
				frame[frame_len - 2] = mbus_checksum(frame);
				ESP_LOGD(TAG, "[%d] Sending init(%d) frame", this->primary_address, this->mbus_init_);
				this->write_array(frame, frame_len);
				this->mbus_state_ = MBUS_STATE_AWAIT_HEADER;
				if (this->bus)
					mbus_timer_last_sent_ = now_;
				this->mbus_timer_ = now_;
				break;

			// resetting the bus
			case MBUS_STATE_BUS_RESET_PRE:
				if (this->primary_address != 0xfe)
				{
					this->mbus_state_ = MBUS_STATE_REQUEST_DATA;
				}
				else
				{
					this->write_array(mbus_reset_frame_, mbus_reset_frame_len_);
					ESP_LOGD(TAG, "Sending first bus reset");
					this->mbus_state_ = MBUS_STATE_BUS_RESET;
					if (this->bus)
						mbus_timer_last_sent_ = now_;
					this->mbus_timer_ = now_;
				}			
				break;

			case MBUS_STATE_BUS_RESET:
				if (now_ < this->mbus_timer_ + this->mbus_timeout_short_)
					break;
				// sending another reset, as the first may be lost
				ESP_LOGD(TAG, "Sending second bus reset");
				this->write_array(mbus_reset_frame_, mbus_reset_frame_len_);
				if (this->bus)
					mbus_timer_last_sent_ = now_;
				this->mbus_timer_ = now_;
				this->mbus_state_ = MBUS_STATE_BUS_RESET_2;
				break;

			case MBUS_STATE_BUS_RESET_2:
				if (now_ < this->mbus_timer_ + this->mbus_timeout_short_)
					break;
				// purge rx buffer
				ESP_LOGD(TAG, "[%d] Purging rx buffer", this->primary_address);
				while (this->available())
					this->read_array(this->telegram, 1);

					// select device on bus
				ESP_LOGD(TAG, "Sending SELECT SECONDARY ADDRESS command");
				this->write_array(this->mbus_select_frame_, mbus_select_frame_len_);
				this->mbus_state_ = MBUS_STATE_AWAIT_SELSCT_SA;
				if (this->bus)
					mbus_timer_last_sent_ = now_;
				this->mbus_timer_ = now_;
				break;

			case MBUS_STATE_AWAIT_SELSCT_SA:
				if (!this->available())
				{
					if (now_ < this->mbus_timer_ + this->mbus_timeout_short_)
						break;
					else
					{
						ESP_LOGE(TAG, "Timeout while waiting for ACK");
						this->mbus_state_ = MBUS_STATE_RETRY;
						break;
					}
				}
				else
				{
					this->read_byte(this->telegram);
					if (this->telegram[0] != mbus_ack_)
					{
						ESP_LOGE(TAG, "Collision while waiting for ACK");
						this->mbus_state_ = MBUS_STATE_RETRY;
						break;
					}
					this->mbus_timer_ = now_;
					this->mbus_state_ = MBUS_STATE_AWAIT_SELSCT_SA_2;
					break;
				}

			// if we got acknowledge, that does not exclude further collision
			case MBUS_STATE_AWAIT_SELSCT_SA_2:
				if (this->available())
				{
					ESP_LOGE(TAG, "Collision while waiting for ACK");
					this->mbus_state_ = MBUS_STATE_RETRY;
					break;
				}
				if (now_ < this->mbus_timer_ + this->mbus_timeout_short_)
					break;
				// ack without collision --> request data
			case MBUS_STATE_REQUEST_DATA:
				// minimum time between requests of different primary ids is 2,1 sec
				if (this->bus && (now_ < mbus_timer_last_sent_ + mbus_delay_))
					break;
				// purge rx buffer
				ESP_LOGD(TAG, "[%d] Purging rx buffer", this->primary_address);
				while (this->available())
					this->read_array(this->telegram, 1);

				ESP_LOGD(TAG, "[%d] Sending REQUEST DATA command", this->primary_address);
				this->write_array(mbus_request_frame_, mbus_request_frame_len_);
				if (this->bus)
					mbus_timer_last_sent_ = now_;
				this->mbus_timer_ = now_;
				this->mbus_state_ = MBUS_STATE_AWAIT_HEADER;
				break;

			case MBUS_STATE_AWAIT_HEADER:
				if (now_ > this->mbus_timer_ + this->mbus_timeout_long_)
				{
					ESP_LOGE(TAG, "[%d] Timeout while waiting for header", this->primary_address);
					this->mbus_state_ = MBUS_STATE_RETRY;
				}
				
				if (this->mbus_init_ == 1 && this->available())
				{
					this->read_byte(this->telegram);
					if (this->telegram[0] != mbus_ack_)
					{
						ESP_LOGE(TAG, "Collision while waiting for ACK");
						this->mbus_state_ = MBUS_STATE_RETRY_WAIT;
						break;
					}
					ESP_LOGD(TAG, "[%d] ACK received", this->primary_address);
					this->mbus_timer_ = now_;
					this->mbus_init_++;
					this->mbus_state_ = MBUS_STATE_INIT;
					break;
				}
				
				if (this->available() < 3)
					break;
				this->read_array(this->telegram, 3);
				if ((this->telegram[0] != mbus_long_frame_) || (this->telegram[1] != this->telegram[2]))
				{
					ESP_LOGE(TAG,  "Invalid header %02hhX %02hhX %02hhX ", this->telegram[0], this->telegram[1], this->telegram[2]);
					this->mbus_state_ = MBUS_STATE_RETRY_WAIT;
					break;
				}
				this->mbus_telegram_len_ = this->telegram[1] + 3;
				ESP_LOGD(TAG, "[%d] Header received, len: %d", this->primary_address, this->telegram[1]);
				// got header, getting the rest of frame
				this->mbus_state_ = MBUS_STATE_AWAIT_DATA;
				break;

			case MBUS_STATE_AWAIT_DATA:
				if (now_ > this->mbus_timer_ + this->mbus_timeout_long_)
				{
					ESP_LOGE(TAG, "Timeout while waiting for data");
					this->mbus_state_ = MBUS_STATE_RETRY;
				}
				if (this->available() < this->mbus_telegram_len_)
					break;
				// entire response received, checking checksum
				this->read_array(&(this->telegram[3]), this->mbus_telegram_len_);
				ESP_LOGD(TAG, "[%d] Data received", this->primary_address);
				if (this->telegram[this->mbus_telegram_len_ + 1] != mbus_checksum(this->telegram))
				{
					char text[30];
					snprintf(text, 30, "Invalid checksum, expected %d", mbus_checksum(this->telegram));
					ESP_LOGE(TAG, text);
					this->mbus_state_ = MBUS_STATE_RETRY_WAIT;
					break;
				}

				if (this->mbus_init_ < 3)
				{
					this->mbus_init_++;
					if (this->mbus_init_ == 3)
					{
						ESP_LOGD(TAG, "[%d] Init sequence complete", this->primary_address);
						this->mbus_state_ = MBUS_STATE_IDLE;
						if (this->bus)
							mbus_uart_locked_ = 0;
						break;
					}
					this->mbus_state_ = MBUS_STATE_INIT;
					break;
				}

				// check header

				// this->telegram[0] to this->telegram[2] checked by statemachine
				// this->telegram[3] start byte

				if (this->telegram[4] != MBUS_CONTROL_RSP_UD)
				{
					ESP_LOGE(TAG, "Unexpected control field %d", this->telegram[4]);
					error = true;
				}

				if (this->telegram[5] != this->primary_address)
				{
					ESP_LOGE(TAG, "Unexpected primary address %d", this->telegram[5]);
					error = true;
				}

				if (this->telegram[6] != MBUS_CI_RESP_VARIABLE)
				{
					ESP_LOGE(TAG, "Unexpected control information field %d", this->telegram[6]);
					error = true;
				}

				// this->telegram[7] to this->telegram[10] secondary address

				char buf[5];
				uint16_t pos;
				for (pos = 10; pos >= 7; pos--)
				{
					sprintf(buf, "%02X", this->telegram[pos]);
					secondary_address_str += buf;
				}
				ESP_LOGD(TAG, "Secondary address received: %s", secondary_address_str.c_str());
				
				// this->telegram[11] to this->telegram[12] manufacturer
				mbus_decode_manufacturer_(buf, this->telegram[11], this->telegram[12]);
				ESP_LOGD(TAG, "Manufacturer: %s", buf);

				// this->telegram[13] generation
				// this->telegram[14] medium
				ESP_LOGD(TAG, "Medium: %02X", this->telegram[14]);
				// this->telegram[15] access number
				// this->telegram[16] error

				if (this->telegram[16] & MBUS_STATUS_APP_ERROR)
				{
					ESP_LOGE(TAG, "Application error");
				}
				if (this->telegram[16] & MBUS_STATUS_TEMPORARY_ERROR)
				{
					ESP_LOGW(TAG, "Temporary error status bit set");
				}
				if (this->telegram[16] & MBUS_STATUS_PERMANENT_ERROR)
				{
					ESP_LOGW(TAG, "Permanent error status bit set. Consider replacing meter.");
				}
				if (this->telegram[16] & MBUS_STATUS_LOW_POWER)
				{
					ESP_LOGW(TAG, "Low power status bit set. Consider replacing meter.");
				}

				// this->telegram[17] to this->telegram[18] signature
				if (this->telegram[17] || this->telegram[18])
				{
					ESP_LOGE(TAG, "Nonzero signature field, possible encryption");
				}

				ESP_LOGD(TAG, "Parsing fixed header done");

				// checksum and header ok,
				// signalling to sensors that there is new data to parse in telegram
				// and releasing uart

				if (1) //(esp_log_level_get(TAG) == ESP_LOG_VERBOSE)
				{
					ESP_LOGD(TAG, "Received telegram, L: %d bytes", mbus_telegram_len_);
					for (pos = 0; pos < this->mbus_telegram_len_ + 3;)
					{
						for (int i = 0; i < 100 && pos < this->mbus_telegram_len_ + 3; i++, pos++)
						{
							s.append(str_sprintf("%02X ", this->telegram[pos]));
						}
						ESP_LOGD(TAG, s.c_str());
						s = {""};
					}
				}
				if (this->bus)
					mbus_uart_locked_ = 0;
				this->mbus_state_ = MBUS_STATE_IDLE;
				if (!error)
				{
					this->telegram_count++;
					this->mbus_status = MBUS_STATUS_OK;
				}
				break;

			case MBUS_STATE_RETRY_WAIT:
				if (now_ > this->mbus_timer_ + this->mbus_timeout_long_)
				{
					this->mbus_state_ = MBUS_STATE_RETRY;
				}
				break;

			case MBUS_STATE_RETRY:
				this->mbus_retry_count_--;
				if (this->mbus_retry_count_)
				{
					if (this->mbus_init_ < 3)
						this->mbus_state_ = MBUS_STATE_INIT;
					else
						this->mbus_state_ = MBUS_STATE_REQUEST_DATA;
					ESP_LOGD(TAG, "retrying");
					break;
				}
				ESP_LOGE(TAG, "Retries exhausted, aborting.");
				if (this->bus)
					mbus_uart_locked_ = 0;
				this->mbus_state_ = MBUS_STATE_IDLE;
				this->mbus_status = MBUS_STATUS_NO_CONNECTION;
				break;

			} // end switch
		}

		void Mbus::update()
		{
			if (bus)
				ESP_LOGD(TAG, "[%d] update(): locked from %d", this->primary_address, mbus_uart_locked_);
			else
				ESP_LOGD(TAG, "[%d] update()", this->primary_address);
		
			this->mbus_update_due_ = true;
		}

		void Mbus::dump_config()
		{
			ESP_LOGCONFIG(TAG, "Mbus:");
			if (this->primary_address != 0xFE)
				ESP_LOGCONFIG(TAG, " Primary address: %02X", this->primary_address);
			else
				ESP_LOGCONFIG(TAG, " Secondary address: %llX", this->secondary_address);
			ESP_LOGCONFIG(TAG, " bus: %s", TRUEFALSE(this->bus));
		}

		float Mbus::get_setup_priority() const
		{
			// After UART bus
			return setup_priority::BUS - 1.0f;
		}

	} // namespace mbus
} // namespace esphome

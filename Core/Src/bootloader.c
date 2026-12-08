#include "bootloader.h"
#include "main.h"
#include <string.h>

extern UART_HandleTypeDef huart2;

//Pre-computed 256 entry lookup table for CRC32.
static uint32_t fcstab_32[256] =
{
  0x00000000, 0x77073096, 0xee0e612c, 0x990951ba,
  0x076dc419, 0x706af48f, 0xe963a535, 0x9e6495a3,
  0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988,
  0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91,
  0x1db71064, 0x6ab020f2, 0xf3b97148, 0x84be41de,
  0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
  0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec,
  0x14015c4f, 0x63066cd9, 0xfa0f3d63, 0x8d080df5,
  0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172,
  0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b,
  0x35b5a8fa, 0x42b2986c, 0xdbbbc9d6, 0xacbcf940,
  0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
  0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116,
  0x21b4f4b5, 0x56b3c423, 0xcfba9599, 0xb8bda50f,
  0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924,
  0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d,
  0x76dc4190, 0x01db7106, 0x98d220bc, 0xefd5102a,
  0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
  0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818,
  0x7f6a0dbb, 0x086d3d2d, 0x91646c97, 0xe6635c01,
  0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e,
  0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457,
  0x65b0d9c6, 0x12b7e950, 0x8bbeb8ea, 0xfcb9887c,
  0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
  0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2,
  0x4adfa541, 0x3dd895d7, 0xa4d1c46d, 0xd3d6f4fb,
  0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0,
  0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9,
  0x5005713c, 0x270241aa, 0xbe0b1010, 0xc90c2086,
  0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
  0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4,
  0x59b33d17, 0x2eb40d81, 0xb7bd5c3b, 0xc0ba6cad,
  0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a,
  0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683,
  0xe3630b12, 0x94643b84, 0x0d6d6a3e, 0x7a6a5aa8,
  0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
  0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe,
  0xf762575d, 0x806567cb, 0x196c3671, 0x6e6b06e7,
  0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc,
  0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5,
  0xd6d6a3e8, 0xa1d1937e, 0x38d8c2c4, 0x4fdff252,
  0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
  0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60,
  0xdf60efc3, 0xa867df55, 0x316e8eef, 0x4669be79,
  0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236,
  0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f,
  0xc5ba3bbe, 0xb2bd0b28, 0x2bb45a92, 0x5cb36a04,
  0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
  0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a,
  0x9c0906a9, 0xeb0e363f, 0x72076785, 0x05005713,
  0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38,
  0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21,
  0x86d3d2d4, 0xf1d4e242, 0x68ddb3f8, 0x1fda836e,
  0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
  0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c,
  0x8f659eff, 0xf862ae69, 0x616bffd3, 0x166ccf45,
  0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2,
  0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db,
  0xaed16a4a, 0xd9d65adc, 0x40df0b66, 0x37d83bf0,
  0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
  0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6,
  0xbad03605, 0xcdd70693, 0x54de5729, 0x23d967bf,
  0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94,
  0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d
};

void disable_and_clear_interrupts();
void unitialize_peripherals();
void jump_to_app();
bool check_if_app_valid();
uint32_t crc32(unsigned char *cp, int len);
uint32_t crc32_helper(uint32_t fcs, unsigned char *cp, int len);
void run_update_mode();
bool is_user_button_pressed(uint32_t window_ms);
int16_t read_packet(uint8_t *buf);

/**
 * @brief Main bootloader function
 * @retval none
 * 
 */
void bootloader_main() {
  if (!check_if_app_valid() || is_user_button_pressed(5000)) {
    uint8_t msg[] = "Entering update mode...\r\n";
    HAL_UART_Transmit(&huart2, msg, sizeof(msg) - 1, HAL_MAX_DELAY);
    run_update_mode();
  } else {
    uint8_t msg[] = "Valid app detected in flash, and USER button was not pressed. Jumping to app...\r\n";
    HAL_UART_Transmit(&huart2, msg, sizeof(msg) - 1, HAL_MAX_DELAY);
    jump_to_app();
  }
}

/**
 * @brief Reads the app's image header
 * @retval true if success; false if failure
 */
bool check_if_app_valid() {
  uint32_t app_magic_number = *(volatile uint32_t *)APP_HEADER_ADDR;
  
  if (app_magic_number != MAGIC_NUMBER) {
    uint8_t error_msg[] = "Invalid app; Magic number does not match.\r\n";
    HAL_UART_Transmit(&huart2, error_msg, sizeof(error_msg) - 1, HAL_MAX_DELAY);
    return false;
  }

  uint32_t header_version = *(volatile uint32_t *)(APP_HEADER_ADDR + 4);
  if (header_version != HEADER_VERSION) {
    uint8_t error_msg[] = "Invalid app; App header version does not match.\r\n";
    HAL_UART_Transmit(&huart2, error_msg, sizeof(error_msg) - 1, HAL_MAX_DELAY);
    return false;
  }

  uint32_t app_size = *(volatile uint32_t *)(APP_HEADER_ADDR + 8);
  if (app_size > FLASH_SIZE) {
    uint8_t error_msg[] = "Invalid app; App is too large to fit into flash.\r\n";
    HAL_UART_Transmit(&huart2, error_msg, sizeof(error_msg) - 1, HAL_MAX_DELAY);
    return false;
  }

  uint32_t app_crc32 = *(volatile uint32_t *)(APP_HEADER_ADDR + 12);
  uint32_t computed_crc32 = crc32((unsigned char *)APP_START_ADDR, app_size);
  if (computed_crc32 != app_crc32) {
    uint8_t error_msg[] = "Invalid app; App CRC32 does not match.\r\n";
    HAL_UART_Transmit(&huart2, error_msg, sizeof(error_msg) - 1, HAL_MAX_DELAY);
    return false;
  }

  return true;
}

/**
  * @brief  Reads the app's SP and reset handler value from its vector table, performs a basic check on both values,
  * disables interrupts and uninitializes peripherals, and jumps to the app.
  * @retval none
  */
void jump_to_app() {
  uint32_t app_sp = *(volatile uint32_t *)APP_START_ADDR;
  uint32_t app_rst_isr = *(volatile uint32_t *)(APP_START_ADDR + 4);

  disable_and_clear_interrupts();
  unitialize_peripherals();

  __set_MSP(app_sp);
  ((void (*)(void))app_rst_isr)();
}

/**
 * @brief Disables all interrupts and clears all pending interrupts
 * @retval none
 */
void disable_and_clear_interrupts() {
  __disable_irq();

  //Stop SysTick from raising new interrupts
  SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
  
  for (int i = 0; i < 8; i++) {
    //Disable NVIC interrupts
    NVIC->ICER[i] = 0xFFFFFFFFU;
    //Clear pending NVIC IRQs
    NVIC->ICPR[i] = 0xFFFFFFFFU;
  }

  //Clear pending SysTick & PendSV IRQs
  SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;

  //Unsure if necessary; Cortex M4 generic user guide suggests this to ensure
  //subsequent instructions are not executed until these finish executing.
  __DSB();
  __ISB();
}

/**
 * @brief Uninitializes all peripherals initialized by bootloader.
 * @retval none
 * 
 */
void unitialize_peripherals() {
  //Unitialize USART2
  HAL_UART_DeInit(&huart2);
}

/**
 * @brief Computes CRC32 of data.
 * 
 * @param cp  Data pointer address
 * @param len length of data
 * @retval uint32_t computed CRC32 of data
 */
uint32_t crc32(unsigned char *cp, int len) {
  return crc32_helper(0xffffffff, cp, len) ^ 0xffffffff;
}

/**
 * @brief crc32 helper function to generate a new "Frame Check Sequence".
 * Taken from: https://datatracker.ietf.org/doc/html/rfc1662 (page 23)
 * 
 * @param fcs starting frame check sequence 
 * @param cp  data pointer
 * @param len length of data
 * @retval uint32_t frame check sequence
 */
uint32_t crc32_helper(uint32_t fcs, unsigned char *cp, int len) {
  while (len--) fcs = (((fcs) >> 8) ^ fcstab_32[((fcs) ^ (*cp++)) & 0xff]);
  return (fcs);
}

/**
 * @brief waits to check if the USER button was pressed within a pre-determined window
 *
 * @param window_ms millisecond window to press the button
 * @retval bool true for button pressed; false for button not pressed
 */
bool is_user_button_pressed(uint32_t window_ms) {
  uint32_t start = HAL_GetTick();

  while (HAL_GetTick() - start < window_ms) {
    if (HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET) return true;
  }

  return false;
}

/**
 * @brief allows user to upload new firmware to flash so bootloader can verify and jump to new app
 *
 * @retval none 
 */
void run_update_mode() {
  uint8_t packet_buf[MAX_PACKET_LENGTH];
  uint8_t max_retries = 5;

  int16_t packet_length;

  const char *msg = "";

  for (int i = 0; i < max_retries; i++) {
    packet_length = read_packet(packet_buf);
    if (packet_length >= 0) break;
    else {
      msg = "Packet failed to send. Try again.\r\n";
      HAL_UART_Transmit(&huart2, (const uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
    }
  }

  if (packet_length < 0) {
    msg = "Packet failed to send too many times. Exiting.\r\n";
    HAL_UART_Transmit(&huart2, (const uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
    return;
  }
}

/**
 * @brief reads a packet from external source. Could be either the header packet or the app chunk packet.
 *
 * @param buf buffer to store the packet content into
 * @retval int16_t length of packet (-1 for abortion)
 */
int16_t read_packet(uint8_t *buf) {
  uint8_t max_retries = 5;
  uint8_t retry_counter = 0;
  uint16_t max_timeout = 2000;

  //Read start byte
  const char *msg = "Waiting for start byte.\r\n";
  HAL_UART_Transmit(&huart2, (const uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);

  uint8_t start_byte;
  while (retry_counter < max_retries) {
    if (HAL_UART_Receive(&huart2, &start_byte, 1, max_timeout) == HAL_OK) {
      if (start_byte != PACKET_START_BYTE) {
        msg = "Invalid start byte received. Try again.\r\n";
        HAL_UART_Transmit(&huart2, (const uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
        retry_counter++;
      } else break;
    } else retry_counter++;
  }

  //Tried too many times and couldn't get the start byte; abort.
  if (retry_counter >= max_retries) return -1;
  retry_counter = 0;

  //Read type byte
  msg = "Waiting for type byte.\r\n";
  HAL_UART_Transmit(&huart2, (const uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);

  uint8_t type_byte;
  while (retry_counter < max_retries) {
    if (HAL_UART_Receive(&huart2, &type_byte, 1, max_timeout) == HAL_OK) {
      if ((type_byte != HEADER_TYPE_BYTE) && (type_byte != APP_CHUNK_TYPE_BYTE) && (type_byte != DONE_TYPE_BYTE)) {
        msg = "Invalid type byte received. Try again.\r\n";
        HAL_UART_Transmit(&huart2, (const uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
        retry_counter++;
      } else break;
    } else retry_counter++;
  }

  if (retry_counter >= max_retries) return -1;
  retry_counter = 0;

  //Read seq byte
  msg = "Waiting for seq byte.\r\n";
  HAL_UART_Transmit(&huart2, (const uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);

  uint8_t seq_byte;
  while (retry_counter < max_retries) {
    if (HAL_UART_Receive(&huart2, &seq_byte, 1, max_timeout) != HAL_OK) retry_counter++;
    else break;
  }

  if (retry_counter >= max_retries) return -1;
  retry_counter = 0;

  //Read len bytes
  msg = "Waiting for len bytes.\r\n";
  HAL_UART_Transmit(&huart2, (const uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);

  uint16_t len_bytes;
  while (retry_counter < max_retries) {
    if (HAL_UART_Receive(&huart2, (uint8_t *)&len_bytes, 2, max_timeout) == HAL_OK) {
      if (len_bytes > MAX_PACKET_DATA_LENGTH) {
        msg = "Length too long. Try again.\r\n";
        HAL_UART_Transmit(&huart2, (const uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
        retry_counter++;
      } else break;
    } else retry_counter++;
  }

  if (retry_counter >= max_retries) return -1;
  retry_counter = 0;

  //Read data bytes
  msg = "Waiting for data bytes.\r\n";
  HAL_UART_Transmit(&huart2, (const uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);

  uint8_t data[len_bytes];
  for (int i = 0; i < len_bytes; i++) {
    while (retry_counter < max_retries) {
      if (HAL_UART_Receive(&huart2, &data[i], 1, max_timeout) != HAL_OK) retry_counter++;
      else break;
    }

    if (retry_counter >= max_retries) return -1;
  }
  
  retry_counter = 0;

  //Read CRC32 bytes
  msg = "Waiting for CRC32 bytes.\r\n";
  HAL_UART_Transmit(&huart2, (const uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);

  uint32_t crc32;
  while (retry_counter < max_retries) {
    if (HAL_UART_Receive(&huart2, (uint8_t *)&crc32, 4, max_timeout) != HAL_OK) retry_counter++;
    else break;
  }

  if (retry_counter >= max_retries) return -1;
  
  int16_t i = 0;
  buf[i++] = start_byte;
  buf[i++] = type_byte;
  buf[i++] = seq_byte;

  // 2-byte length, little-endian (swap the two lines for big-endian)
  buf[i++] = (uint8_t)(len_bytes & 0xFF);
  buf[i++] = (uint8_t)(len_bytes >> 8);

  // payload: copy the bytes data points to, not the pointer itself
  memcpy(&buf[i], data, len_bytes);
  i += len_bytes;

  // 4-byte CRC, little-endian
  buf[i++] = (uint8_t)(crc32);
  buf[i++] = (uint8_t)(crc32 >> 8);
  buf[i++] = (uint8_t)(crc32 >> 16);
  buf[i++] = (uint8_t)(crc32 >> 24);

  return i;
}
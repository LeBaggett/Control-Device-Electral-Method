#ifndef BENCH_CONFIG_H
#define BENCH_CONFIG_H
#define BENCH_VERSION "0.4.5-f767-current"
#ifndef BENCH_CURRENT_ADC_ENABLED
#define BENCH_CURRENT_ADC_ENABLED 0
#endif
#if BENCH_CURRENT_ADC_ENABLED != 0 && BENCH_CURRENT_ADC_ENABLED != 1
#error "BENCH_CURRENT_ADC_ENABLED must be 0 or 1"
#endif
/* Set the calibrated OUT sensitivity and zero offset for each channel.
 * Zero sensitivity leaves current unavailable while ADC diagnostics remain. */
#define BENCH_CURRENT_MEASURE_UV_PER_A 0U
#define BENCH_CURRENT_MEASURE_ZERO_UV 0U
#define BENCH_CURRENT_HEAT_UV_PER_A 0U
#define BENCH_CURRENT_HEAT_ZERO_UV 0U
/* First circuit bring-up: keep locked until PA4 voltage is checked without DUT.
 * Override only for a deliberate electrical bench test; zero DAC is not a relay. */
#ifndef BENCH_SOURCE2_DAC_UNLOCKED
#define BENCH_SOURCE2_DAC_UNLOCKED 0U
#endif
#define BENCH_SOURCE2_REFERENCE_MV 3300U
#define BENCH_SOURCE2_MAX_MV 2000U
#define BENCH_SOURCE2_MAX_MA 1818U
#define BENCH_SOURCE2_LINK_TIMEOUT_MS 5000U
#if BENCH_SOURCE2_DAC_UNLOCKED != 0U || BENCH_SOURCE2_REFERENCE_MV < 2000U || BENCH_SOURCE2_REFERENCE_MV > 3600U
#error "Invalid source 2 DAC lock/reference"
#endif
#if BENCH_SOURCE2_MAX_MV > 2000U || BENCH_SOURCE2_MAX_MV > BENCH_SOURCE2_REFERENCE_MV || BENCH_SOURCE2_MAX_MA > 1818U || BENCH_SOURCE2_LINK_TIMEOUT_MS < 1000U
#error "Unsafe source 2 configuration"
#endif
/* Input-pin voltage only; nominal VDDA, not an external reference or DUT gain. */
#define BENCH_ADC_REFERENCE_MV 3300U
#define BENCH_ADC_SAMPLE_HZ 1000U
#define BENCH_ADC_STALE_MS 250U
#if BENCH_ADC_REFERENCE_MV < 1800U || BENCH_ADC_REFERENCE_MV > 3600U
#error "Invalid nominal analog reference"
#endif
#if BENCH_ADC_SAMPLE_HZ < 100U || BENCH_ADC_SAMPLE_HZ > 10000U || (1000000U % BENCH_ADC_SAMPLE_HZ) != 0
#error "ADC sample rate must divide 1 MHz and be 100..10000 Hz"
#endif
/* N1040i menu must match. Parity: 0 none, 1 even, 2 odd (8 data + 1 stop). */
#define BENCH_N1040_ENABLED 1
/* Separate IHM bus: Delta master -> STM slave, read-only bench map. */
#define BENCH_HMI_ENABLED 1U
#define BENCH_HMI_ADDRESS 1U
#define BENCH_HMI_BAUD 9600U
#define BENCH_HMI_PARITY 0U
#if BENCH_HMI_ENABLED > 1 || BENCH_HMI_ADDRESS < 1 || BENCH_HMI_ADDRESS > 247 || BENCH_HMI_PARITY > 2
#error "Invalid HMI enable/address/parity"
#endif
#if BENCH_HMI_BAUD < 1200U || BENCH_HMI_BAUD > 115200U
#error "Unsupported HMI baud"
#endif
/* 0: automatic-direction module (VCC/TX/RX/GND); 1: PD4 drives DE+/RE. */
#define BENCH_RS485_MANUAL_DIRECTION 0U
#if BENCH_RS485_MANUAL_DIRECTION != 0 && BENCH_RS485_MANUAL_DIRECTION != 1
#error "RS485 direction must be automatic (0) or manual (1)"
#endif
#define BENCH_RS485_BAUD 115200U
#define BENCH_RS485_PARITY 0U
#define BENCH_N1040_COUNT 3U
#define BENCH_N1040_ADDR1 247U
#define BENCH_N1040_ADDR2 246U
#define BENCH_N1040_ADDR3 245U
/* Bench experiment: set 0 and rebuild/flash to restore the prior cadence.
 * Stable pre-experiment source: c58b296. UART baud and safety limits unchanged. */
#define BENCH_N1040_FAST_POLL 1U
#if BENCH_N1040_FAST_POLL == 1
#define BENCH_N1040_POLL_MS 25U
#define BENCH_N1040_WEB_REFRESH_MS 250U
#elif BENCH_N1040_FAST_POLL == 0
#define BENCH_N1040_POLL_MS 250U
#define BENCH_N1040_WEB_REFRESH_MS 1000U
#else
#error "BENCH_N1040_FAST_POLL must be 0 or 1"
#endif
#define BENCH_N1040_TIMEOUT_MS 400U
#define BENCH_N1040_STALE_MS 5000U
#if BENCH_N1040_COUNT < 1 || BENCH_N1040_COUNT > 3 || BENCH_RS485_PARITY > 2
#error "Invalid N1040i node count or parity"
#endif
#if BENCH_RS485_BAUD < 1200U || BENCH_RS485_BAUD > 115200U
#error "RS485 baud outside supported bench range"
#endif
#if BENCH_N1040_ADDR1 < 1 || BENCH_N1040_ADDR1 > 247 || BENCH_N1040_ADDR2 < 1 || BENCH_N1040_ADDR2 > 247 || BENCH_N1040_ADDR3 < 1 || BENCH_N1040_ADDR3 > 247
#error "Modbus slave addresses must be 1..247"
#endif
#if BENCH_N1040_COUNT > 1 && BENCH_N1040_ADDR1 == BENCH_N1040_ADDR2
#error "Duplicate Modbus addresses"
#endif
#if BENCH_N1040_COUNT > 2 && (BENCH_N1040_ADDR3 == BENCH_N1040_ADDR1 || BENCH_N1040_ADDR3 == BENCH_N1040_ADDR2)
#error "Duplicate Modbus addresses"
#endif
#define BENCH_HEARTBEAT_MS 500U
#define BENCH_LINK_POLL_MS 250U
#define BENCH_IP_A 192
#define BENCH_IP_B 168
#define BENCH_IP_C 7
#define BENCH_IP_D 2
#define BENCH_POWER_ENABLED 0
#if BENCH_POWER_ENABLED != 0
#error "This bring-up firmware has no power-control implementation"
#endif
#endif

#ifndef BENCH_CONFIG_H
#define BENCH_CONFIG_H
#define BENCH_VERSION "0.5.4-f767-report-link"
#define BENCH_VERSION_WORD 0x0504U
#ifndef BENCH_CURRENT_ADC_ENABLED
#define BENCH_CURRENT_ADC_ENABLED 0
#endif
#if BENCH_CURRENT_ADC_ENABLED != 0 && BENCH_CURRENT_ADC_ENABLED != 1
#error "BENCH_CURRENT_ADC_ENABLED must be 0 or 1"
#endif
/* Enter measured sensitivity and zero here after calibrating the MAX471.
 * At zero sensitivity, only the bench uses the nominal fallback below. */
#define BENCH_CURRENT_UV_PER_A 0U
#define BENCH_CURRENT_ZERO_UV 0U
#define BENCH_CURRENT_NOMINAL_UV_PER_A 1000000U /* 1 V/A at PA3; check shield gain. */
#define MVP_SOURCES_GPIO_ENABLED 0
#define MVP_TSP_SWITCH_GPIO_ENABLED 0
/* First circuit bring-up: keep locked until PA4 voltage is checked without DUT.
 * Override only for a deliberate electrical bench test; zero DAC is not a relay. */
#ifndef BENCH_SOURCE2_DAC_UNLOCKED
#define BENCH_SOURCE2_DAC_UNLOCKED 0U
#endif
#define BENCH_SOURCE2_REFERENCE_MV 3300U
#define BENCH_SOURCE2_MAX_MV 2000U
#define BENCH_SOURCE2_MAX_MA 1818U
#define BENCH_SOURCE2_MAX_OFFSET_UA 10000 /* Testbench command trim, ±10 mA. */
#define BENCH_SOURCE2_LINK_TIMEOUT_MS 5000U
#if BENCH_SOURCE2_DAC_UNLOCKED > 1U
#error "Invalid DAC enable"
#endif
#if BENCH_SOURCE2_DAC_UNLOCKED && (!defined(THERMA_PRODUCTION) || !MVP_SOURCES_GPIO_ENABLED || !MVP_TSP_SWITCH_GPIO_ENABLED)
#error "Source 2 requires the production TSP output drivers"
#endif
#if BENCH_SOURCE2_REFERENCE_MV < 2000U || BENCH_SOURCE2_REFERENCE_MV > 3600U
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
/* Delta is Modbus master. Map 4 includes the simulated procedure mailbox. */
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
/* Reserved on the NOVUS RS485 bus. No queries or commands are sent to this node. */
#define MVP_OVEN_RS485_ADDRESS 244U
#if MVP_OVEN_RS485_ADDRESS < 1 || MVP_OVEN_RS485_ADDRESS > 247 || \
    MVP_OVEN_RS485_ADDRESS == BENCH_N1040_ADDR1 || \
    MVP_OVEN_RS485_ADDRESS == BENCH_N1040_ADDR2 || \
    MVP_OVEN_RS485_ADDRESS == BENCH_N1040_ADDR3
#error "Invalid reserved oven Modbus address"
#endif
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
/* Simulated plant settings. Physical power remains locked on this target. */
/* Initial timings for bring-up. Verify relay and MOSFET delays on the scope
 * before using this profile for an electrical test. */
#define BENCH_RELAY_OFF_SETTLE_MS 100U
#define BENCH_SOURCE_SELECT_SETTLE_MS 100U
#define BENCH_RELAY_ON_SETTLE_MS 100U
#define BENCH_TSP_FIRST_VF_DELAY_US 30U
#define MVP_TSP_PERIOD_US 1000U
#define MVP_TSP_SCAN_COUNT 32U
#if BENCH_TSP_FIRST_VF_DELAY_US < 1U || BENCH_TSP_FIRST_VF_DELAY_US > MVP_TSP_PERIOD_US
#error "TSP first trigger delay must be between 1 us and the capture period"
#endif
#define BENCH_DUT_MAX_LIMIT_TENTHS 1500
#define BENCH_SIM_SETTLE_MS 100U
#define BENCH_SIM_CAPTURE_INTERVAL_MS 100U
#ifdef THERMA_PRODUCTION
#define BENCH_SESSION_SAMPLES (MVP_TSP_SCAN_COUNT+2U)
#else
#define BENCH_SESSION_SAMPLES 32U
#endif
#define BENCH_SIM_MAX_POINTS 16U
#define BENCH_SIM_CAL_MIN_TENTHS 0
#define BENCH_SIM_CAL_MAX_TENTHS 1200
#define BENCH_SIM_AMBIENT_TENTHS 250
#define BENCH_SIM_MAX_HEAT_S 120U
#define BENCH_SIM_SOURCE1_STEP_MA 250U
#define BENCH_SIM_SOURCE1_MAX_MA 2000U
#define BENCH_SIM_MEASURE_UA 2000U

/* Board pin assignments. GPIO symbols are expanded only in hardware files. */
/* NUCLEO-F767ZI / MB1137, UM1974. LD1 PB0, LD2 PB7, LD3 PB14. */
#define BENCH_LED_GREEN_PORT GPIOB
#define BENCH_LED_GREEN_PIN GPIO_PIN_0
#define BENCH_LED_YELLOW_PORT GPIOB
#define BENCH_LED_YELLOW_PIN GPIO_PIN_7
#define BENCH_LED_RED_PORT GPIOB
#define BENCH_LED_RED_PIN GPIO_PIN_14
#define BENCH_ETH_PA_PINS (GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_7)
#define BENCH_ETH_PC_PINS (GPIO_PIN_1|GPIO_PIN_4|GPIO_PIN_5)
#define BENCH_ETH_PG_PINS (GPIO_PIN_11|GPIO_PIN_13)
#define BENCH_ETH_PB_PINS GPIO_PIN_13
/* PD4 is reserved only for BENCH_RS485_MANUAL_DIRECTION=1.
 * Automatic-direction modules use no DE/RE GPIO.
 * USART2: independent of USART3/ST-LINK virtual COM and RMII pins.
 * PD4 drives DE and /RE tied together: LOW=receive, HIGH=transmit. */
#define BENCH_RS485_TX_PIN GPIO_PIN_5
#define BENCH_RS485_RX_PIN GPIO_PIN_6
#define BENCH_RS485_DIR_PORT GPIOD
#define BENCH_RS485_DIR_PIN GPIO_PIN_4
/* Actual IHM wiring confirmed 2026-11-27: PD1=TX, PD0=RX, AF8.
 * Keep port, clock and diagnostic names together when remapping. */
#define BENCH_HMI_PORT GPIOD
#define BENCH_HMI_GPIO_CLOCK_ENABLE() __HAL_RCC_GPIOD_CLK_ENABLE()
#define BENCH_HMI_TX_PIN GPIO_PIN_1
#define BENCH_HMI_RX_PIN GPIO_PIN_0
#define BENCH_HMI_TX_NAME "PD1"
#define BENCH_HMI_RX_NAME "PD0"
/* ADC1 input 6, single-ended: PA6. No front-end gain assumed. */
#define BENCH_ADC_PORT GPIOA
#define BENCH_ADC_PIN GPIO_PIN_6
#define BENCH_ADC_CHANNEL ADC_CHANNEL_6
#define BENCH_ADC_PIN_NAME "PA6"
#define BENCH_ADC_GPIO_CLOCK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()
/* MAX471 output after voltage conditioning. CN9-1. */
#define BENCH_CURRENT_PIN GPIO_PIN_3
#define BENCH_CURRENT_CHANNEL ADC_CHANNEL_3
/* Source 2 analog command, reserved with the bench DAC lock active. */
#define BENCH_SOURCE2_DAC_PORT GPIOA
#define BENCH_SOURCE2_DAC_PIN GPIO_PIN_4
#define BENCH_SOURCE2_DAC_CHANNEL DAC_CHANNEL_1
#define BENCH_SOURCE2_DAC_NAME "PA4"
#define BENCH_SOURCE2_DAC_GPIO_CLOCK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()

/* Proposed actuator header bank. The locked bench leaves these pins idle.
 * Match the resistor combinations and active levels to the power board. */
#define BENCH_ACTUATOR_PORT GPIOD
#define BENCH_SOURCE1_STEP_BIT0_PIN GPIO_PIN_11
#define BENCH_SOURCE1_STEP_BIT1_PIN GPIO_PIN_12
#define BENCH_SOURCE1_STEP_BIT2_PIN GPIO_PIN_13
#define BENCH_CURRENT_SELECT_PIN GPIO_PIN_14
#define BENCH_DUT_ENABLE_PIN GPIO_PIN_15
#define BENCH_SOURCE_SELECT_PIN GPIO_PIN_10

/* MVP source routing. Verify PE7..PE12 against the shield before enabling. */
/* PD14: HIGH selects measurement, LOW selects heating. */
#define MVP_TSP_SWITCH_PORT GPIOD
#define MVP_TSP_SWITCH_PIN BENCH_CURRENT_SELECT_PIN
#define MVP_TSP_SWITCH_CLOCK_ENABLE() __HAL_RCC_GPIOD_CLK_ENABLE()
#define MVP_TSP_SWITCH_HEAT_HIGH 0
#define MVP_SOURCES_CLOCK_ENABLE() do { \
    __HAL_RCC_GPIOD_CLK_ENABLE(); __HAL_RCC_GPIOE_CLK_ENABLE(); \
} while (0)
#define MVP_SOURCE1_SELECTOR {GPIOD, BENCH_SOURCE_SELECT_PIN}
#define MVP_SOURCE2_SELECTOR {GPIOE, GPIO_PIN_12}
#define MVP_SUPPLY_RELAY {GPIOD, BENCH_DUT_ENABLE_PIN}
#define MVP_BANK_RELAYS { \
    {GPIOD, BENCH_SOURCE1_STEP_BIT0_PIN}, \
    {GPIOD, BENCH_SOURCE1_STEP_BIT1_PIN}, \
    {GPIOD, BENCH_SOURCE1_STEP_BIT2_PIN}, \
    {GPIOE, GPIO_PIN_7}, {GPIOE, GPIO_PIN_8}, {GPIOE, GPIO_PIN_9}, \
    {GPIOE, GPIO_PIN_10}, {GPIOE, GPIO_PIN_11} \
}
#define MVP_SOURCE1_TABLE { \
    {250, 0xFF}, {500, 0x7F}, {750, 0x3F}, {1000, 0x1F}, \
    {1250, 0x0F}, {1500, 0x07}, {1750, 0x03}, {2000, 0x01} \
}

/* Oven command reservation. Scaling/interface circuit to be confirmed. */
#define BENCH_OVEN_DAC_PORT GPIOA
#define BENCH_OVEN_DAC_PIN GPIO_PIN_5
#define BENCH_OVEN_DAC_CHANNEL DAC_CHANNEL_2
#endif

#ifdef THERMA_PRODUCTION
#define MVP_K_SEED_TEMP_TENTHS 300U
#define MVP_K_MIN_SPACING_TENTHS 500U
#define MVP_K_REQUIRED_DUTS 12U
#define MVP_K_MAX_CV_PERCENT 3.0
/* Provisional phase values, independent of each other. */
#define MVP_OVEN_WAIT_TIMEOUT_MS 600000U
#define MVP_OVEN_CAPTURE_BAND_TENTHS 5
#define MVP_K_MEASUREMENT_SOURCE_MA 250U /* PD14 stays in measurement. */
#define MVP_TSP_HEATING_LIMIT_S 60U
#define MVP_CASE_NOVUS_ADDRESS BENCH_N1040_ADDR1
#define MVP_CASE_LIMIT_TOLERANCE_TENTHS 10  /* +1.0 C, clamped to the hard maximum. */
#if MVP_CASE_LIMIT_TOLERANCE_TENTHS < 0 || MVP_CASE_LIMIT_TOLERANCE_TENTHS > 20
#error "Case limit tolerance must be between 0 and 2.0 C"
#endif
/* Allow for the round-robin period with three instruments. */
#define MVP_SENSOR_PV_MAX_AGE_MS 1500U
#define MVP_SENSOR_STATUS_MAX_AGE_MS 5000U
#endif

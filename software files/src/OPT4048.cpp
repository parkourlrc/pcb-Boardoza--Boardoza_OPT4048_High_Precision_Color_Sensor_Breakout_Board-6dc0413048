#include "OPT4048.h"

//
// Sensor powers up in MODE_POWER_DOWN (bits [5:4] = 0).
// We write a clean config to bring it into continuous mode.
//
// Target: RANGE_AUTO + CONV_TIME_100MS + MODE_CONTINUOUS + LATCH_LATCHED
//
//   Bit layout: [15]=QWAKE [14]=0 [13:10]=RANGE [9:6]=CONV_TIME [5:4]=OP_MODE
//               [3]=LATCH [2]=INT_POL [1:0]=FAULT_COUNT
//
//   RANGE_AUTO(12)    << 10 = 0x3000
//   CONV_100MS(8)     <<  6 = 0x0200
//   CONTINUOUS(3)     <<  4 = 0x0030
//   LATCH_LATCHED(1)  <<  3 = 0x0008
//   ──────────────────────────────────
//   Total             =        0x3238
//
#define DEFAULT_CONFIG \
    ( ((uint16_t)RANGE_AUTO       << CFG_RANGE_SHIFT)     | \
      ((uint16_t)CONV_TIME_100MS  << CFG_CONV_TIME_SHIFT)  | \
      ((uint16_t)MODE_CONTINUOUS  << CFG_OP_MODE_SHIFT)    | \
      ((uint16_t)LATCH_LATCHED    << CFG_LATCH_SHIFT) )

// Default INT_CFG:
//   [15:7]  = 128  MUST always be written this way (0x8000 when bit15=1)
//   [4]     = 1    INT_DIR = output
//   [0]     = 1    I2C_BURST enabled (auto-increment read pointer)
//
// We keep I2C_BURST=1 and INT_DIR=1 (output), INT_CFG=3 (all channels done)
#define DEFAULT_INT_CFG \
    ( INTCFG_FIXED_BITS                                            | \
      ((uint16_t)1                    << INTCFG_INT_DIR_SHIFT)     | \
      ((uint16_t)INT_CFG_ALL_CHANNELS << INTCFG_INT_CFG_SHIFT)     | \
      ((uint16_t)1                    << INTCFG_I2C_BURST_SHIFT) )

// ─── Constructor ──────────────────────────────────────────────────────────────

/**
 * @brief Default constructor. Initialises shadow registers; call begin() before use.
 */
OPT4048::OPT4048()
    : _wire(nullptr),
      _address(OPT4048_ADDR_GND),
      _configReg(DEFAULT_CONFIG),
      _intCfgReg(DEFAULT_INT_CFG)
{}

/**
 * @brief Initialise the sensor, verify communication, and apply default configuration.
 *
 * Probes the I2C bus, then writes:
 *   - CONFIG (0x0A): auto-range, 100 ms/channel, continuous, latched interrupt
 *   - INT_CFG (0x0B): INT pin output, INT after all 4 channels, burst mode on
 *
 * The CONV_READY_FLAG (register 0x0C bit[2]) is cleared automatically when
 * register 0x0A is written with any non-zero value.
 *
 * @param address I2C address. Use one of the OPT4048_ADDR_* constants.
 * @param wire    TwoWire instance (default: Wire).
 * @return true  if the sensor acknowledged and configuration succeeded.
 * @return false on I2C NACK or bus error.
 */
bool OPT4048::begin(uint8_t address, TwoWire &wire)
{
    _wire    = &wire;
    _address = address;
    _wire->begin();

    // Probe: zero-byte write to see if device ACKs
    _wire->beginTransmission(_address);
    if (_wire->endTransmission() != 0) {
        return false;
    }

    // Apply configuration — this also clears CONV_READY_FLAG
    applyConfig();
    applyIntConfig();
    return true;
}

/**
 * @brief Set the per-channel conversion time.
 *
 * Total 4-channel measurement time = 4 × chosen time.
 * At CONV_TIME_100MS, reading all channels takes 400 ms worst-case.
 *
 * @param convTime One of the OPT4048_ConversionTime enum values (0–11).
 */
void OPT4048::setConversionTime(OPT4048_ConversionTime convTime)
{
    _configReg &= ~((uint16_t)0x0F << CFG_CONV_TIME_SHIFT);
    _configReg |=  ((uint16_t)convTime << CFG_CONV_TIME_SHIFT);
    applyConfig();
}

/**
 * @brief Set the full-scale illuminance range.
 *
 * Valid manual values: 0–6 (2.2 klux – 144 klux).
 * RANGE_AUTO (12 / 0xC) enables built-in per-channel automatic range selection,
 * which is TI's recommended mode.
 *
 * @param range One of the OPT4048_Range enum values.
 */
void OPT4048::setRange(OPT4048_Range range)
{
    _configReg &= ~((uint16_t)0x0F << CFG_RANGE_SHIFT);
    _configReg |=  ((uint16_t)range << CFG_RANGE_SHIFT);
    applyConfig();
}

/**
 * @brief Set the sensor operating mode.
 *
 * The device powers up in MODE_POWER_DOWN and must be explicitly set to
 * MODE_CONTINUOUS or one of the one-shot modes before data is produced.
 *
 * @param mode One of the OPT4048_OperationMode enum values.
 */
void OPT4048::setOperationMode(OPT4048_OperationMode mode)
{
    _configReg &= ~((uint16_t)0x03 << CFG_OP_MODE_SHIFT);
    _configReg |=  ((uint16_t)mode << CFG_OP_MODE_SHIFT);
    applyConfig();
}

/**
 * @brief Configure the interrupt flag latch behaviour.
 *
 * LATCH_LATCHED (default): flags persist until register 0x0C is read.
 * LATCH_TRANSPARENT: flags update transparently each conversion.
 *
 * @param latch LATCH_TRANSPARENT or LATCH_LATCHED.
 */
void OPT4048::setLatchMode(OPT4048_LatchMode latch)
{
    _configReg &= ~((uint16_t)0x01 << CFG_LATCH_SHIFT);
    _configReg |=  ((uint16_t)latch << CFG_LATCH_SHIFT);
    applyConfig();
}

/**
 * @brief Set the number of consecutive fault events required to trigger the INT pin.
 *
 * @param faultCount FAULT_COUNT_1 / 2 / 4 / 8.
 */
void OPT4048::setFaultCount(OPT4048_FaultCount faultCount)
{
    _configReg &= ~((uint16_t)0x03 << CFG_FAULT_COUNT_SHIFT);
    _configReg |=  ((uint16_t)faultCount << CFG_FAULT_COUNT_SHIFT);
    applyConfig();
}

/**
 * @brief Enable or disable the Quick Wake feature for one-shot mode.
 *
 * When QWAKE=1 the sensor does not fully power down between one-shot triggers,
 * reducing wake-up latency at the cost of higher quiescent current.
 *
 * @param enable true to enable Quick Wake, false to disable.
 */
void OPT4048::setQuickWake(bool enable)
{
    if (enable)
        _configReg |=  ((uint16_t)1 << CFG_QWAKE_SHIFT);
    else
        _configReg &= ~((uint16_t)1 << CFG_QWAKE_SHIFT);
    applyConfig();
}

/**
 * @brief Configure the hardware INT pin behaviour.
 *
 * Writes register 0x0B.  The reserved bits [15:7] are always written as 0x8000
 * as required.
 *
 * INT_CFG values:
 *   INT_CFG_SMBUS_ALERT  (0): threshold comparison via SMBus alert
 *   INT_CFG_NEXT_CHANNEL (1): 1 µs pulse after each single channel conversion
 *   INT_CFG_ALL_CHANNELS (3): 1 µs pulse after all 4 channels complete (recommended)
 *
 * @param intCfg           INT pin function.
 * @param polarity         Active-low (default) or active-high.
 * @param thresholdChannel Channel whose result is compared (0–3). Used when
 *                         INT_CFG_SMBUS_ALERT is selected.
 */
void OPT4048::setIntConfig(OPT4048_IntCfg intCfg,
                            OPT4048_IntPolarity polarity,
                            uint8_t thresholdChannel)
{
    // Update INT_POL in config register
    _configReg &= ~((uint16_t)0x01 << CFG_INT_POL_SHIFT);
    _configReg |=  ((uint16_t)polarity << CFG_INT_POL_SHIFT);
    applyConfig();

    // Build INT_CFG register — always preserve mandatory bits
    _intCfgReg  = INTCFG_FIXED_BITS;
    _intCfgReg |= (uint16_t)1 << INTCFG_INT_DIR_SHIFT;                          // INT = output
    _intCfgReg |= ((uint16_t)(intCfg & 0x03)               << INTCFG_INT_CFG_SHIFT);
    _intCfgReg |= ((uint16_t)(thresholdChannel & 0x03)      << INTCFG_THRESH_CH_SHIFT);
    _intCfgReg |= (uint16_t)1 << INTCFG_I2C_BURST_SHIFT;                        // keep burst on
    applyIntConfig();
}

/**
 * @brief Enable or disable I2C burst (auto-increment) read mode.
 *
 * When enabled (default), the register pointer auto-increments after every 2-byte
 * read, allowing all channel registers to be read in a single burst transaction.
 *
 * @param enable true to enable burst mode, false to disable.
 */
void OPT4048::enableBurstMode(bool enable)
{
    if (enable)
        _intCfgReg |=  (uint16_t)1 << INTCFG_I2C_BURST_SHIFT;
    else
        _intCfgReg &= ~((uint16_t)1 << INTCFG_I2C_BURST_SHIFT);
    applyIntConfig();
}

/**
 * @brief Set the low and high illuminance thresholds for the INT pin comparator.
 *
 * Thresholds are stored as 12-bit result + 4-bit exponent (same format as output
 * registers but without the counter/CRC bits).  The conversion from lux uses the
 * inverse of the lux equation:
 *
 *   ADC_CODES_TH = THRESHOLD_H_RESULT << (8 + THRESHOLD_H_EXPONENT)
 *
 * @param lowLux  Fault Low threshold in lux.
 * @param highLux Fault High threshold in lux.
 */
void OPT4048::setThresholds(float lowLux, float highLux)
{
    encodeThreshold(lowLux,  false);
    encodeThreshold(highLux, true);
}

/**
 * @brief Read all four channels from the sensor.
 *
 * Each channel occupies two consecutive 16-bit registers:
 *   MSB register: [15:12]=EXPONENT  [11:0]=RESULT_MSB
 *   LSB register: [15:8]=RESULT_LSB  [7:4]=COUNTER  [3:0]=CRC
 *
 * The expanded ADC code is: (RESULT_MSB << 8 | RESULT_LSB) << EXPONENT
 *
 * Note: reading register 0x0C (FLAGS) is NOT done here to avoid inadvertently
 * clearing latched flags.  Call readFlags() separately when needed.
 *
 * @param[out] raw  Struct filled with expanded ADC counts for CH0–CH3 and
 *                  the rolling counters.
 * @return true  on success, false on I2C error.
 */
bool OPT4048::readAllChannels(OPT4048RawData &raw)
{
    const uint8_t msbRegs[4] = {
        OPT4048_REG_CH0_MSB,
        OPT4048_REG_CH1_MSB,
        OPT4048_REG_CH2_MSB,
        OPT4048_REG_CH3_MSB
    };
    const uint8_t lsbRegs[4] = {
        OPT4048_REG_CH0_LSB,
        OPT4048_REG_CH1_LSB,
        OPT4048_REG_CH2_LSB,
        OPT4048_REG_CH3_LSB
    };
    uint32_t *chPtr[4] = {&raw.ch0, &raw.ch1, &raw.ch2, &raw.ch3};

    for (uint8_t i = 0; i < 4; i++) {
        uint16_t msb = readRegister(msbRegs[i]);
        uint16_t lsb = readRegister(lsbRegs[i]);
        *chPtr[i]    = decodeChannel(msb, lsb, raw.counter[i]);
    }
    return true;
}

/**
 * @brief Calculate photopic illuminance in lux from raw ADC data.
 *
 *   lux = adc_codes_ch1 × 2.15 × 10⁻³
 *
 * CH1 (Y) is the photopic channel whose spectral response closely matches
 * the CIE 1931 V(λ) luminosity function.
 *
 * @param raw Previously obtained from readAllChannels().
 * @return Illuminance in lux.
 */
float OPT4048::getLux(const OPT4048RawData &raw)
{
    return LUX_COEFF * (float)raw.ch1;
}

/**
 * @brief Estimate Correlated Colour Temperature (CCT) in Kelvin.
 *
 * Implements McCamy's formula:
 *   n   = (CIEx − 0.3320) / (0.1858 − CIEy)
 *   CCT = 437·n³ + 3601·n² + 6861·n + 5517
 *
 * CCT is meaningful only for illuminants close to the black body locus.
 *
 * @param raw Previously obtained from readAllChannels().
 * @return CCT in Kelvin, or 0.0 for dark/zero-sum scenes.
 */
float OPT4048::getCCT(const OPT4048RawData &raw)
{
    float X   = (float)raw.ch0;
    float Y   = (float)raw.ch1;
    float Z   = (float)raw.ch2;
    float sum = X + Y + Z;

    if (sum < 1e-6f) return 0.0f;

    float cx = X / sum;
    float cy = Y / sum;
    float n  = (cx - 0.3320f) / (0.1858f - cy);

    return 437.0f * n * n * n
         + 3601.0f * n * n
         + 6861.0f * n
         + 5517.0f;
}

/**
 * @brief Compute lux, CCT, CIE xy and CIE 1976 LUV u'v' in a single call.
 *
 * CIE 1931 xy chromaticity:
 *   x = X/(X+Y+Z),  y = Y/(X+Y+Z)
 *
 * CIE 1976 uniform chromaticity:
 *   u' = 4X / (X + 15Y + 3Z)
 *   v' = 9Y / (X + 15Y + 3Z)
 *
 * @param raw Previously obtained from readAllChannels().
 * @return OPT4048ColorData with all fields populated (zeroed if scene too dark).
 */
OPT4048ColorData OPT4048::getColorData(const OPT4048RawData &raw)
{
    OPT4048ColorData d = {0};

    float X = (float)raw.ch0;
    float Y = (float)raw.ch1;
    float Z = (float)raw.ch2;

    d.lux = getLux(raw);
    d.cct = getCCT(raw);

    float sum = X + Y + Z;
    if (sum > 1e-6f) {
        d.x = X / sum;
        d.y = Y / sum;
    }

    float denom = X + 15.0f * Y + 3.0f * Z;
    if (denom > 1e-6f) {
        d.u = 4.0f * X / denom;
        d.v = 9.0f * Y / denom;
    }

    return d;
}

/**
 * @brief Read and decode the FLAGS register (0x0C).
 *
 * In latched mode, reading this register clears FLAG_H and FLAG_L.
 *
 * CONVERSION_READY_FLAG is cleared when register 0x0A is read OR written with
 * any non-zero value — NOT by reading register 0x0C.
 *
 * @return OPT4048Flags struct with individual boolean fields.
 */
OPT4048Flags OPT4048::readFlags()
{
    OPT4048Flags f = {false, false, false, false};
    uint16_t reg   = readRegister(OPT4048_REG_FLAGS);

    f.flagLow      = (reg & FLAG_FLAG_L_MASK)     != 0;
    f.flagHigh     = (reg & FLAG_FLAG_H_MASK)     != 0;
    f.convReady    = (reg & FLAG_CONV_READY_MASK) != 0;
    f.overloadFlag = (reg & FLAG_OVERLOAD_MASK)   != 0;

    return f;
}

/**
 * @brief Explicitly clear all latched flags by writing 0x0000 to register 0x0C.
 *
 * Not strictly necessary since readFlags() clears latched threshold flags
 * automatically, but can be useful to dismiss a threshold event without
 * reading all flag details.
 */
void OPT4048::clearFlags()
{
    writeRegister(OPT4048_REG_FLAGS, 0x0000);
}

/**
 * @brief Poll the CONVERSION_READY_FLAG without disturbing latched threshold flags.
 *
 * Reads register 0x0C.  Note that doing so will also clear latched FLAG_H / FLAG_L
 * in LATCH_LATCHED mode.  If you need threshold flags, call readFlags() and inspect
 * the returned struct instead.
 *
 * @return true when at least one complete conversion cycle is ready to read.
 */
bool OPT4048::isDataReady()
{
    return (readRegister(OPT4048_REG_FLAGS) & FLAG_CONV_READY_MASK) != 0;
}

/**
 * @brief Read the device identification register (0x11).
 *
 * The OPT4048 returns 0x0820 at reset (DIDL=0x2, DIDH=0x021 per p.32).
 * Use this to confirm a genuine OPT4048 is present on the bus.
 *
 * @return 16-bit register content; 0x0000 on I2C error.
 */
uint16_t OPT4048::getDeviceID()
{
    return readRegister(OPT4048_REG_DEVICE_ID);
}

// ─── Private Helpers ─────────────────────────────────────────────────────────

/**
 * @brief Write 16 bits to a sensor register over I2C.
 *
 * Protocol:
 *   START → device addr (W) → register addr → MSByte → LSByte → STOP
 *
 * @param reg   8-bit register address.
 * @param value 16-bit value, transmitted MSB first.
 * @return true on ACK, false on NACK or bus error.
 */
bool OPT4048::writeRegister(uint8_t reg, uint16_t value)
{
    _wire->beginTransmission(_address);
    _wire->write(reg);
    _wire->write((uint8_t)(value >> 8));
    _wire->write((uint8_t)(value & 0xFF));
    return (_wire->endTransmission() == 0);
}

/**
 * @brief Read 16 bits from a sensor register over I2C.
 *
 * Protocol:
 *   START → device addr (W) → register addr → repeated START
 *   → device addr (R) → MSByte → LSByte → NACK → STOP
 *
 * @param reg 8-bit register address.
 * @return 16-bit register content; 0x0000 on error.
 */
uint16_t OPT4048::readRegister(uint8_t reg)
{
    _wire->beginTransmission(_address);
    _wire->write(reg);
    _wire->endTransmission(false);   // repeated START

    if (_wire->requestFrom(_address, (uint8_t)2) < 2) {
        return 0x0000;
    }
    uint16_t v  = (uint16_t)_wire->read() << 8;
    v          |= (uint16_t)_wire->read();
    return v;
}

/**
 * @brief Decode one channel's MSB+LSB register pair into a linear ADC count.
 *
 * Output format:
 *
 *   MSB register [15:12] = EXPONENT_CHx  (4 bits)
 *   MSB register [11:0]  = RESULT_MSB    (12 most-significant ADC bits)
 *   LSB register [15:8]  = RESULT_LSB    (8 least-significant ADC bits)
 *   LSB register [7:4]   = COUNTER_CHx   (rolling, 0–15)
 *   LSB register [3:0]   = CRC_CHx       (not checked here)
 *
 *   MANTISSA = (RESULT_MSB << 8) | RESULT_LSB        [20 bits]
 *   ADC_CODES = MANTISSA << EXPONENT                  [up to 28 bits, Eq.3]
 *
 * @param msb     MSB register value.
 * @param lsb     LSB register value.
 * @param counter Output: rolling counter extracted from lsb[7:4].
 * @return Expanded 32-bit linear ADC code.
 */
uint32_t OPT4048::decodeChannel(uint16_t msb, uint16_t lsb, uint8_t &counter)
{
    uint8_t  exponent = (uint8_t)(msb >> 12);
    uint32_t mantissa = ((uint32_t)(msb & 0x0FFF) << 8) | (uint8_t)(lsb >> 8);
    counter           = (uint8_t)((lsb >> 4) & 0x0F);
    return mantissa << exponent;
}

/**
 * @brief Write the cached CONFIG shadow register to the sensor (register 0x0A).
 *
 * Writing any non-zero value to 0x0A also clears
 * the CONVERSION_READY_FLAG.  All public CONFIG setters call this internally.
 *
 * Bit [14] is a write-only "must write 0" bit — we ensure it stays clear by
 * never setting it in _configReg.
 */
void OPT4048::applyConfig()
{
    writeRegister(OPT4048_REG_CONFIG, _configReg & ~(uint16_t)0x4000);
}

/**
 * @brief Write the cached INT_CFG shadow register to the sensor (register 0x0B).
 *
 * Bits [15:7] MUST always be written as 0x8000 (value 128 in the upper byte). The INTCFG_FIXED_BITS
 * constant ensures this constraint is always satisfied.
 */
void OPT4048::applyIntConfig()
{
    // Guarantee reserved bits are correctly set
    uint16_t safe = (_intCfgReg & 0x007F) | INTCFG_FIXED_BITS;
    writeRegister(OPT4048_REG_INT_CFG, safe);
}

/**
 * @brief Convert a lux value to the 16-bit threshold register format and write it.
 *
 * Threshold registers store a 12-bit RESULT and a 4-bit EXPONENT.
 * The comparison is performed at the expanded linear ADC_CODES level:
 *
 *   ADC_CODES_TH = RESULT << (8 + EXPONENT)
 *
 * Inverse: we compute raw ADC count from lux, then find the smallest exponent
 * such that the 12-bit RESULT field is not saturated.
 *
 * @param lux    Threshold in lux.
 * @param isHigh true → write THRESHOLD_H (0x09),  false → write THRESHOLD_L (0x08).
 */
void OPT4048::encodeThreshold(float lux, bool isHigh)
{
    // Convert lux → linear ADC code (inverse of Eq.9)
    uint32_t adc = (uint32_t)(lux / LUX_COEFF);

    // Find minimum exponent such that RESULT fits in 12 bits.
    // ADC_CODES = RESULT << (8 + exp)  →  RESULT = ADC_CODES >> (8 + exp)
    uint8_t exp = 0;
    while (exp < 15 && (adc >> (8 + exp)) > 0x0FFF) {
        exp++;
    }
    uint16_t result = (uint16_t)(adc >> (8 + exp));
    if (result > 0x0FFF) result = 0x0FFF;   // clamp to 12 bits

    uint16_t word = ((uint16_t)(exp & 0x0F) << 12) | (result & 0x0FFF);
    uint8_t  reg  = isHigh ? OPT4048_REG_THRESH_H : OPT4048_REG_THRESH_L;
    writeRegister(reg, word);
}
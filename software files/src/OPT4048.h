#ifndef OPT4048_H
#define OPT4048_H

#include <Arduino.h>
#include <Wire.h>

// ─── I2C Addresses (datasheet p.20, Table 8) ──────────────────────────────────
#define OPT4048_ADDR_GND  0x44
#define OPT4048_ADDR_VDD  0x45
#define OPT4048_ADDR_SDA  0x46
#define OPT4048_ADDR_SCL  0x47

// ─── Register Addresses (datasheet Figure 8-8, p.24) ─────────────────────────
#define OPT4048_REG_CH0_MSB   0x00  // [15:12]=EXP  [11:0]=RESULT_MSB
#define OPT4048_REG_CH0_LSB   0x01  // [15:8]=RESULT_LSB  [7:4]=COUNTER  [3:0]=CRC
#define OPT4048_REG_CH1_MSB   0x02
#define OPT4048_REG_CH1_LSB   0x03
#define OPT4048_REG_CH2_MSB   0x04
#define OPT4048_REG_CH2_LSB   0x05
#define OPT4048_REG_CH3_MSB   0x06
#define OPT4048_REG_CH3_LSB   0x07
#define OPT4048_REG_THRESH_L  0x08  // [15:12]=THRESH_L_EXP [11:0]=THRESH_L_RESULT
#define OPT4048_REG_THRESH_H  0x09  // [15:12]=THRESH_H_EXP [11:0]=THRESH_H_RESULT (reset=0xBFFF)
#define OPT4048_REG_CONFIG    0x0A  // Main config register (reset=0x3208)
#define OPT4048_REG_INT_CFG   0x0B  // INT config register  (reset=0x8011)
#define OPT4048_REG_FLAGS     0x0C  // Status flags         (reset=0x0000)
#define OPT4048_REG_DEVICE_ID 0x11  // Device ID            (reset=0x0820)

// ─── Register 0x0A (CONFIG) Bit Positions ─────────────────────────────────────
// Datasheet Figure 8-29/30, p.29-30:
// [15]=QWAKE [14]=0 [13:10]=RANGE [9:6]=CONV_TIME [5:4]=OP_MODE
// [3]=LATCH  [2]=INT_POL  [1:0]=FAULT_COUNT
#define CFG_FAULT_COUNT_SHIFT  0    // bits [1:0]   2-bit
#define CFG_INT_POL_SHIFT      2    // bit  [2]     1-bit
#define CFG_LATCH_SHIFT        3    // bit  [3]     1-bit
#define CFG_OP_MODE_SHIFT      4    // bits [5:4]   2-bit
#define CFG_CONV_TIME_SHIFT    6    // bits [9:6]   4-bit
#define CFG_RANGE_SHIFT        10   // bits [13:10] 4-bit
#define CFG_QWAKE_SHIFT        15   // bit  [15]    1-bit

// ─── Register 0x0B (INT_CFG) Bit Positions ────────────────────────────────────
// Datasheet Figure 8-31/32, p.30-31:
// [15:7]=128(MUST WRITE) [6:5]=THRESH_CH_SEL [4]=INT_DIR [3:2]=INT_CFG [1]=0 [0]=I2C_BURST
#define INTCFG_I2C_BURST_SHIFT  0
#define INTCFG_INT_CFG_SHIFT    2   // bits [3:2]
#define INTCFG_INT_DIR_SHIFT    4   // bit  [4]
#define INTCFG_THRESH_CH_SHIFT  5   // bits [6:5]
// Bits [15:7] MUST always be 0x8000 (bit15=1, bits[14:7]=0)
#define INTCFG_FIXED_BITS  0x8000

// ─── Register 0x0C (FLAGS) Bit Positions ──────────────────────────────────────
// Datasheet Figure 8-33/34, p.31:
// [3]=OVERLOAD_FLAG [2]=CONVERSION_READY_FLAG [1]=FLAG_H [0]=FLAG_L
#define FLAG_FLAG_L_MASK      0x0001
#define FLAG_FLAG_H_MASK      0x0002
#define FLAG_CONV_READY_MASK  0x0004
#define FLAG_OVERLOAD_MASK    0x0008

// ─── Lux Coefficient (datasheet Eq.9, p.18) ──────────────────────────────────
#define LUX_COEFF  2.15e-3f

// ─── Enumerations ─────────────────────────────────────────────────────────────

enum OPT4048_ConversionTime : uint8_t {
    CONV_TIME_600US  = 0,
    CONV_TIME_1MS    = 1,
    CONV_TIME_1MS8   = 2,
    CONV_TIME_3MS4   = 3,
    CONV_TIME_6MS5   = 4,
    CONV_TIME_12MS7  = 5,
    CONV_TIME_25MS   = 6,
    CONV_TIME_50MS   = 7,
    CONV_TIME_100MS  = 8,
    CONV_TIME_200MS  = 9,
    CONV_TIME_400MS  = 10,
    CONV_TIME_800MS  = 11
};

enum OPT4048_Range : uint8_t {
    RANGE_2KLUX2  = 0,
    RANGE_4KLUX5  = 1,
    RANGE_9KLUX   = 2,
    RANGE_18KLUX  = 3,
    RANGE_36KLUX  = 4,
    RANGE_72KLUX  = 5,
    RANGE_144KLUX = 6,
    RANGE_AUTO    = 12
};

enum OPT4048_OperationMode : uint8_t {
    MODE_POWER_DOWN = 0,
    MODE_FORCED     = 1,
    MODE_ONE_SHOT   = 2,
    MODE_CONTINUOUS = 3
};

enum OPT4048_IntCfg : uint8_t {
    INT_CFG_SMBUS_ALERT  = 0,
    INT_CFG_NEXT_CHANNEL = 1,
    INT_CFG_ALL_CHANNELS = 3
};

enum OPT4048_IntPolarity : uint8_t {
    INT_POL_ACTIVE_LOW  = 0,
    INT_POL_ACTIVE_HIGH = 1
};

enum OPT4048_FaultCount : uint8_t {
    FAULT_COUNT_1 = 0,
    FAULT_COUNT_2 = 1,
    FAULT_COUNT_4 = 2,
    FAULT_COUNT_8 = 3
};

enum OPT4048_LatchMode : uint8_t {
    LATCH_TRANSPARENT = 0,
    LATCH_LATCHED     = 1
};

// ─── Data Structures ──────────────────────────────────────────────────────────

struct OPT4048RawData {
    uint32_t ch0;         ///< X ADC codes (mantissa << exponent)
    uint32_t ch1;         ///< Y ADC codes (photopic)
    uint32_t ch2;         ///< Z ADC codes
    uint32_t ch3;         ///< W ADC codes (clear/wide-band)
    uint8_t  counter[4];  ///< Rolling conversion counters [0–15] per channel
};

struct OPT4048ColorData {
    float lux;  ///< Illuminance in lux
    float cct;  ///< Correlated Colour Temperature in Kelvin
    float x;    ///< CIE 1931 chromaticity x
    float y;    ///< CIE 1931 chromaticity y
    float u;    ///< CIE 1976 LUV u'
    float v;    ///< CIE 1976 LUV v'
};

struct OPT4048Flags {
    bool overloadFlag;  ///< Light exceeds full-scale range
    bool convReady;     ///< All channels complete
    bool flagHigh;      ///< Result exceeded THRESHOLD_H
    bool flagLow;       ///< Result below THRESHOLD_L
};

// ─── Main Class ───────────────────────────────────────────────────────────────

class OPT4048 {
public:
    OPT4048();

    bool begin(uint8_t address = OPT4048_ADDR_GND, TwoWire &wire = Wire);

    // CONFIG setters (reg 0x0A)
    void setConversionTime(OPT4048_ConversionTime convTime);
    void setRange(OPT4048_Range range);
    void setOperationMode(OPT4048_OperationMode mode);
    void setLatchMode(OPT4048_LatchMode latch);
    void setFaultCount(OPT4048_FaultCount faultCount);
    void setQuickWake(bool enable);

    // INT_CFG setters (reg 0x0B)
    void setIntConfig(OPT4048_IntCfg intCfg,
                      OPT4048_IntPolarity polarity = INT_POL_ACTIVE_LOW,
                      uint8_t thresholdChannel = 1);
    void enableBurstMode(bool enable);

    // Threshold setters (regs 0x08/0x09)
    void setThresholds(float lowLux, float highLux);

    // Data acquisition
    bool readAllChannels(OPT4048RawData &raw);

    // Derived metrics
    float            getLux(const OPT4048RawData &raw);
    float            getCCT(const OPT4048RawData &raw);
    OPT4048ColorData getColorData(const OPT4048RawData &raw);

    // Status
    OPT4048Flags readFlags();
    void         clearFlags();
    bool         isDataReady();
    uint16_t     getDeviceID();

private:
    TwoWire  *_wire;
    uint8_t   _address;
    uint16_t  _configReg;
    uint16_t  _intCfgReg;

    bool     writeRegister(uint8_t reg, uint16_t value);
    uint16_t readRegister(uint8_t reg);
    uint32_t decodeChannel(uint16_t msb, uint16_t lsb, uint8_t &counter);
    void     applyConfig();
    void     applyIntConfig();
    void     encodeThreshold(float lux, bool isHigh);
};

#endif // OPT4048_H
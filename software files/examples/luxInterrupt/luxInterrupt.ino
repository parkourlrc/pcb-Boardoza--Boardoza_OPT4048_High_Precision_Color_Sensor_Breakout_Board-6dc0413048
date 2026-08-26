/**
 * Demonstrates:
 *   1. Multi-address device initialisation (up to 4 on one bus).
 *   2. Conversion time and range configuration (including auto-range).
 *   3. Reading all four channels (CIE XYZ tristimulus + Clear).
 *   4. Computing Lux, CCT, CIE xy, and CIE LUV colour metrics.
 *   5. One-shot mode with polled data-ready.
 *   6. Hardware INT pin threshold triggering with interrupt service routine.
 * @author  Eray Eroglu <eray.eroglu@boardoza.com>
 * @version 1.0.0
 */

#include <Wire.h>
#include "OPT4048.h"

// Hardware Pin 
#define INT_PIN  2   // Connect OPT4048 INT pin here (active-low by default)

// Sensor Instance
OPT4048 colorSensor;

// Interrupt Flag
volatile bool thresholdTriggered = false;

// ISR 
void onThreshold() {
    thresholdTriggered = true;
}

void setup()
{
    Serial.begin(115200);
    delay(100);
    Serial.println(F("=============================================="));
    Serial.println(F("  Boardoza OPT4048 Colour Sensor Demo v1.0.0 "));
    Serial.println(F("=============================================="));

    //  1. Initialise sensor at I2C address 0x44 (ADDR = GND) 
    //  Change to OPT4048_ADDR_VDD/SDA/SCL for a different address.
    if (!colorSensor.begin(OPT4048_ADDR_VDD)) {
        Serial.println(F("[ERROR] OPT4048 not found – check wiring and address!"));
        while (true);   // halt
    }
    Serial.print(F("[OK]   Device detected. ID = 0x"));
    Serial.println(colorSensor.getDeviceID(), HEX);

    //  2. Configure conversion time and range 
    //  For indoor lighting a 100 ms conversion time gives excellent SNR.
    colorSensor.setConversionTime(CONV_TIME_100MS);

    //  Auto-range lets the sensor pick the optimal scale per channel.
    colorSensor.setRange(RANGE_AUTO);

    //  Latched mode: flags persist until read, preventing missed events.
    colorSensor.setLatchMode(LATCH_LATCHED);

    //  3. Configure hardware INT for threshold triggering 
    //  Alert when illuminance crosses 500 lux (low) or 2000 lux (high).
    colorSensor.setThresholds(500.0f, 2000.0f);
    colorSensor.setIntConfig(
        INT_CFG_SMBUS_ALERT,        // threshold comparison mode
        INT_POL_ACTIVE_LOW,
        1                           // CH1 (Y/Photopic) drives the threshold
    );

    pinMode(INT_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(INT_PIN), onThreshold, FALLING);

    //       Switch to continuous mode; interrupt fires whenever threshold crossed.
    colorSensor.setOperationMode(MODE_CONTINUOUS);

    Serial.println(F("[OK]   Configuration complete. Starting measurements.\n"));
}

// 
void loop()
{
    //  A. Continuous-mode measurement 
    OPT4048RawData  raw;
    if (colorSensor.readAllChannels(raw)) {

        OPT4048ColorData color = colorSensor.getColorData(raw);

        Serial.println(F(" Measurement "));

        // Illuminance
        Serial.print(F("  Lux     : "));
        Serial.print(color.lux, 2);
        Serial.println(F(" lx"));

        // Correlated Colour Temperature
        Serial.print(F("  CCT     : "));
        Serial.print(color.cct, 0);
        Serial.println(F(" K"));

        // CIE 1931 xy chromaticity
        Serial.print(F("  CIE xy  : x = "));
        Serial.print(color.x, 4);
        Serial.print(F("  y = "));
        Serial.println(color.y, 4);

        // CIE 1976 LUV uniform chromaticity
        Serial.print(F("  CIE LUV : u' = "));
        Serial.print(color.u, 4);
        Serial.print(F("  v' = "));
        Serial.println(color.v, 4);

    } else {
        Serial.println(F("[WARN] Channel read failed – retrying…"));
    }

    //  B. Threshold interrupt handling 
    if (thresholdTriggered) {
        thresholdTriggered = false;
        OPT4048Flags flags = colorSensor.readFlags();  // reading clears latched flags

        Serial.println(F("\n[INT] Threshold event!"));
        if (flags.flagHigh) Serial.println(F("      ↑ Illuminance above 2000 lux"));
        if (flags.flagLow)  Serial.println(F("      ↓ Illuminance below  500 lux"));
        if (flags.overloadFlag) Serial.println(F("      ⚠ ADC overflow detected"));
    }

    //  C. One-shot mode demo (uncomment to try) 
    // oneShopDemo();

    Serial.println();
    delay(1000);
}

// 
/**
 * @brief Optional demo showing one-shot triggered measurement with polled
 *        CONV_READY flag – useful for low-power applications.
 *
 * Call from loop() or setup() to exercise this mode independently.
 */
void oneShotDemo()
{
    Serial.println(F("\n One-Shot Demo "));

    // Trigger a single conversion; sensor returns to power-down afterwards.
    colorSensor.setOperationMode(MODE_ONE_SHOT);

    // Poll CONV_READY with a timeout of 2 × max conv time (800 ms × 4 ch = ~3.2 s)
    uint32_t timeout = millis() + 4000;
    while (!colorSensor.isDataReady() && millis() < timeout) {
        delay(10);
    }

    if (!colorSensor.isDataReady()) {
        Serial.println(F("[WARN] One-shot timed out"));
        return;
    }

    OPT4048RawData raw;
    colorSensor.readAllChannels(raw);
    Serial.print(F("  One-shot Lux: "));
    Serial.println(colorSensor.getLux(raw), 2);

    // Return to continuous for the main loop
    colorSensor.setOperationMode(MODE_CONTINUOUS);
}

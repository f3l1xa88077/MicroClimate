#include "bme.h"

float seaLevel = 0;

void init_bme(int sck, int miso, int mosi, int cs, DFRobot_BME68x_SPI &bme)
{
    // Initialisation
    SPI.begin(sck, miso, mosi, cs);

    uint8_t rslt = 1;
    while (rslt != 0) {
        rslt = bme.begin();
        if (rslt != 0) {
            Serial.println("bme begin failure");
            delay(2000);
        }
    }

    // Keep gas heater off during calibration and outdoor temperature logging
    bme.setGasHeater(0, 0);

    // Calibration
    bme.startConvert();
    delay(250);
    bme.update();

    seaLevel = bme.readSeaLevel(24.0); // Local height above sea level
    Serial.print("seaLevel :");
    Serial.println(seaLevel);
}

void print_bme(DFRobot_BME68x_SPI &bme)
{
    bme.startConvert();
    delay(250);
    bme.update();
    Serial.println();
    Serial.print("temperature(C) :");
    Serial.println(bme.readTemperature() / 100, 2);
    Serial.print("pressure(Pa) :");
    Serial.println(bme.readPressure());
    Serial.print("humidity(%rh) :");
    Serial.println(bme.readHumidity() / 1000, 2);
    Serial.print("gas resistance(ohm) :");
    Serial.println(bme.readGasResistance());
}
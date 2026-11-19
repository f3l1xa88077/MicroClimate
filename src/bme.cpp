#include "bme.h"

float seaLevel = 0;

void init_bme(int sck, int miso, int mosi, int cs, DFRobot_BME68x_SPI bme)
{

    // Initialisation
    SPI.begin(sck, miso, mosi, cs);

    uint8_t rslt = 1;
    while(rslt != 0) {
        rslt = bme.begin();
        if(rslt != 0) {
            Serial.println("bme begin failure");
            delay(2000);
        }
    }

    // Calibration
    bme.startConvert();
    delay(1000);
    bme.update();

    /*You can use an accurate altitude to calibrate sea level air pressure. 
    *And then use this calibrated sea level pressure as a reference to obtain the calibrated altitude.
    *In this case,525.0m is chendu accurate altitude.
    */
    seaLevel = bme.readSeaLevel(24.0); // Local height above sea level (edited already)
    Serial.print("seaLevel :");
    Serial.println(seaLevel);

    bool res = bme.setGasHeater(320, 150); // At initialization, the default heating layer target temperature is 320 and the duration is 150ms
}

void print_bme(DFRobot_BME68x_SPI bme)
{
    bme.startConvert();
    delay(1000);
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
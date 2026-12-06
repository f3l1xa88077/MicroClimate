#ifndef BME_H
#define BME_H

#include "DFRobot_BME68x.h"

extern float seaLevel;

void init_bme(int sck, int miso, int mosi, int cs, DFRobot_BME68x_SPI &bme);

void print_bme(DFRobot_BME68x_SPI &bme);

#endif
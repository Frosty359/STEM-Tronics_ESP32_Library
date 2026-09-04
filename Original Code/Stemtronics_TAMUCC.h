#ifndef Stemtronics_TAMUCC_h
#define Stemtronics_TAMUCC_h

#include <Arduino.h>
#include <FastLED.h>

#define WIDTH      16 
#define HEIGHT     16
#define NUM_LEDS   256
#define DATA_PIN   23
#define BRIGHTNESS 12

struct color {
  bool isRainbow = false;
  uint8_t r=0, g=0, b=0;
  int pattern = 1;
  int offset = 0;
  int rate = 15;
  int intensity = 25;
};




void setupDisplay();
void clearDisplay();
void show();

void setPixel(uint8_t x, uint8_t y, color c);

void setRGB(uint8_t rgbMatrix[HEIGHT][WIDTH][3]);
void setPixels(bool mask[HEIGHT][WIDTH], color c);

void drawCircle(float center_x, float center_y, float radius, color c);

void drawLine(float x1, float y1, float x2, float y2, float thickness, color c);
void drawLineAngle(float x, float y, float angle_deg, float length, float thickness, color c);

void update_matrix();


color ColorRGB(uint8_t r, uint8_t g, uint8_t b);
color rainbow(int pattern, int offset = 0, int rate = 15, int intensity = 25);


#endif
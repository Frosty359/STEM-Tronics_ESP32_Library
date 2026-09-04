#include "Stemtronics_TAMUCC.h"

//used internally
CRGB leds[NUM_LEDS];


//used internally
color matrix[HEIGHT][WIDTH];

//color white = ColorRGB(255, 255, 255); defines color with 3 rgb values
color ColorRGB(uint8_t r, uint8_t g, uint8_t b) {
  color c;
  c.isRainbow = false;
  c.r = r;
  c.g = g;
  c.b = b;
  return c;
}


//color white = rainbow(2, 0, 12, 20); defines changing color with pattern (nuber 1-4 for different patterns), color offset, rate of change, and intensity of change between neigboring pixels
color rainbow(int pattern, int offset, int rate, int intensity) {
  color c;
  c.isRainbow = true;
  c.pattern = pattern;
  c.offset = offset;
  c.rate = rate;
  c.intensity = intensity;
  return c;
}



//Run this at the begining in setup
void setupDisplay() {
  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  clearDisplay();
  show();
}


//Sets display to blank
void clearDisplay() {
  for(int y=0; y<HEIGHT; y++)
    for(int x=0; x<WIDTH; x++) {
      matrix[y][x] = color();   // fixed
      leds[y*WIDTH + x] = CRGB(0,0,0);
    }
}


//used internally
void show() {
  FastLED.show();
}


//sets a specific pixel to a specific color. defined with x, y, z, and the color object
void setPixel(uint8_t x, uint8_t y, color c) {
  if(x >= WIDTH || y >= HEIGHT) return;
  matrix[y][x] = c;

}


//sets a rgb matrix for a 16x16 array of rgb arrays:
//Here is an example except it should be 16x16 instead of 3x3, good luck (uint8_t picture[16][16][3])
/*
uint8_t picture[3][3][3] = {
  {{255,0,0},{0,0,0},{0,0,0}},
  {{0,0,0},{0,255,0},{0,0,0}},
  {{0,0,0},{0,0,0},{0,0,255}}
};
*/
void setRGB(uint8_t rgbMatrix[HEIGHT][WIDTH][3]) {
  for(int y=0; y<HEIGHT; y++)
    for(int x=0; x<WIDTH; x++) {
      uint8_t r = rgbMatrix[y][x][0];
      uint8_t g = rgbMatrix[y][x][1];
      uint8_t b = rgbMatrix[y][x][2];
      if(r != 0 || g != 0 || b != 0)
        setPixel(x, y, ColorRGB(r, g, b));
    }
}

//sets a mask to a certain color
//here is an example of a mask except it should be 16x16 instead of 3x3 (uint8_t picture[16][16])
/*
uint8_t picture[3][3] = {
  {1,0,0},
  {0,1,0},
  {0,0,1}
};
*/
void setPixels(bool mask[HEIGHT][WIDTH], color c) {
  for(int y=0; y<HEIGHT; y++)
    for(int x=0; x<WIDTH; x++)
      if(mask[y][x])
        setPixel(x, y, c);
}


//draws circle at center and radius and color
void drawCircle(float center_x, float center_y, float radius, color c) {
  for (int x = 0; x < WIDTH; x++) {
    for (int y = 0; y < HEIGHT; y++) {
      float distance = sqrt(pow((x - center_x), 2) + pow((y - center_y), 2));
      if (distance < radius) {
        setPixel(x, y, c);
      }
    }
  }
}

//Draws line from point a to b with two x values and two y values and a given thickness and color
void drawLine(float x1, float y1, float x2, float y2, float thickness, color c) {
  float dx = x2 - x1;
  float dy = y2 - y1;
  float length = sqrt(dx*dx + dy*dy);
  if (length == 0) return;
  float ux = dx / length;
  float uy = dy / length;
  float px = -uy;
  float py = ux;
  float halfThick = thickness / 2.0f;
  for (int x = 0; x < WIDTH; x++) {
    for (int y = 0; y < HEIGHT; y++) {
      float vx = x - x1;
      float vy = y - y1;
      float proj = vx * ux + vy * uy;
      if (proj < 0 || proj > length) continue;
      float dist = fabs(vx * px + vy * py);
      if (dist <= halfThick) {
        setPixel(x, y, c);
      }
    }
  }
}

//same as before except defines line with denter point and angle with specific length and thickness and color
void drawLineAngle(float x, float y, float angle_deg, float length, float thickness, color c) {
  float rad = angle_deg * 3.14159265f / 180.0f;
  float x2 = x + length * cos(rad);
  float y2 = y + length * sin(rad);
  drawLine(x, y, x2, y2, thickness, c);
}



//run on every loop
void update_matrix() {
  unsigned long t = millis() / 10;
  for(int y=0; y<HEIGHT; y++) {
    for(int x=0; x<WIDTH; x++) {
      uint16_t idx = (y % 2 == 0) ? (y * WIDTH) + x : (y * WIDTH) + (WIDTH - 1 - x);
      color c = matrix[y][x];
      if(c.isRainbow) {
        int p = c.pattern;
        int off = c.offset + t * matrix[y][x].rate / 10;
        if(p == 1) {
          leds[idx] = CHSV((x*c.intensity + off) % 256, 255, 255);
        } else if(p == 2) {
          leds[idx] = CHSV(((x + y)*c.intensity + off) % 256, 255, 255);
        } else if(p == 3) {
          leds[idx] = CHSV((int)(sqrt((pow((x-7.5),2)+pow((y-7.5),2)))*c.intensity*2 + off), 255, 255);
        } else {
          leds[idx] = CHSV(off % 256, 255, 255);
        }
      }
      else{
        leds[idx] = CRGB(c.r, c.g, c.b);
      }
    }
  }
  show();
}
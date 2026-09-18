#include <LED_Matrix.h> // import the LED_Matrix library
#include <MatrixAvatar.h> // import the MatrixAvatar library
#include <Arduino.h>


LEDMatrix<16, 16, 23> matrix; // Creates a matrix object with a 
                              // 16 width, 16 height, data pin 23
                              // LEDMatrix<width, height, data_pin> objectName;

MatrixAvatar<16, 16, 23> avatarDrawer(matrix); // creates the avatarDrawer which will
                                               // handle all avatar drawing functions
                                               // MatrixAvatar<width, height, data_pin> objectName(matrix object);

// This 2d array holds the rgb color palette of the avatar
// this can be customized to the kids liking
// const uint8_t = constant 8 bit integer data type
// myPalette is the name of the 2d array and [] is the array that holds the array of colors [3 for rgb]
const uint8_t myPalette[][3] = {
  {0,   0,   0},     // 0 = Transparent
  {255, 0,   0},     // 1 = Red 
  {0,   0,   255},   // 2 = Blue 
  {255, 255, 0},     // 3 = Yellow
  {241, 194, 125},   // 4 = Skin yellow
  {25, 25, 25},      // 5 = Black (the LED's cant display black)
  {150, 75, 0},      // 6 = Brown
};

// 16x16 avatar in grid form using the palette colors
uint8_t mario[16][16]{
    {0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 0, 0, 6, 6, 6, 4, 4, 4, 5, 4, 0, 0, 0, 0},
    {0, 0, 0, 6, 4, 6, 4, 4, 4, 4, 5, 4, 4, 4, 0, 0},
    {0, 0, 0, 6, 4, 6, 6, 4, 4, 4, 4, 5, 4, 4, 4, 0},
    {0, 0, 0, 6, 6, 4, 4, 4, 4, 4, 5, 5, 5, 5, 0, 0},
    {0, 0, 0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 4, 0, 0, 0},
    {0, 0, 0, 0, 1, 1, 2, 1, 1, 1, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 2, 1, 1, 2, 1, 1, 1, 0, 0, 0},
    {0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 1, 1, 1, 1, 0, 0},
    {0, 0, 4, 4, 1, 2, 3, 2, 2, 3, 2, 1, 4, 4, 0, 0},
    {0, 0, 4, 4, 4, 2, 2, 2, 2, 2, 2, 4, 4, 4, 0, 0},
    {0, 0, 4, 4, 2, 2, 2, 2, 2, 2, 2, 2, 4, 4, 0, 0},
    {0, 0, 0, 0, 2, 2, 2, 0, 0, 2, 2, 2, 0, 0, 0, 0},
    {0, 0, 0, 6, 6, 6, 0, 0, 0, 0, 6, 6, 6, 0, 0, 0},
    {0, 0, 6, 6, 6, 6, 0, 0, 0, 0, 6, 6, 6, 6, 0, 0}
};

void setup() {
    Serial.begin(115200); //Serial band line to talk to ESP so we can 
                        //see the output in the serial monitor.

    matrix.begin(); // Initialize the matrix (gets all the pins ready to talk to the matrix)

    //load the avatar and palette into the class memory
    // .load(avatar array, palette array)
    avatarDrawer.load(mario, myPalette);

    //draw the avatar
    avatarDrawer.draw();
    delay(2000); // wait 2 seconds

}

void loop() {

    //avatarDrawer has some basic animation functions like moveLeft/Right/Up/Down
    //without parameters these functions (like .moveLeft() ) will move the entire
    // avatar. These move functions can also take a palette number as a parameter
    // like (.moveLeft(1) red for this palette) and it will ONLY move that color
    //instead of the whole avatar

    avatarDrawer.moveLeft(); // moves avatar to the left
    avatarDrawer.draw(); // draws the avatar
    delay(2000); // wait 2 seconds

    avatarDrawer.moveRight();
    avatarDrawer.draw();
    delay(2000);
}
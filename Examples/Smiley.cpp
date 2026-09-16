#include <LED_Matrix.h> // import the LED_Matrix library
#include <Arduino.h>


LEDMatrix<16, 16, 23> matrix; // Creates a matrix object with a 
                              // 16 width, 16 height, data pin 23
                              // LEDMatrix<width, height, data_pin> objectName;

void setup() {
    Serial.begin(115200); //Serial band line to talk to ESP so we can 
                        //see the output in the serial monitor.

    matrix.begin(); // Initialize the matrix (gets all the pins ready to talk to the matrix)

    // first we do individual pixels
    //sets the pixel at (0, 0) to red (RGB 255, 0, 0) using the solid color method of the matrix object
    // matrix.setPixel(x, y, color) method is used to set the color of a specific pixel in the matrix.
    matrix.setPixel(0, 0, matrix.solid(255, 0, 0)); // Set pixel at (0, 0) to red
    matrix.setPixel(0, 1, matrix.solid(0, 255, 0)); // Set pixel at (0, 1) to green
    matrix.setPixel(1, 0, matrix.solid(0, 0, 255)); // Set pixel at (1, 0) to blue

    //can use rainbow instead of solid to set a pixel to a rainbow pattern
    matrix.setPixel(1, 1, matrix.rainbow(1)); // Set pixel at (1, 1) to rainbow pattern 1

    //then drawing shapes
    //draws a yellow line from (2, 2) to (2, 5) using the drawLine method of the matrix object
    // matrix.drawLine(x1, y1, x2, y2, thickness, color) method is used to draw a line on the matrix.
    matrix.drawLine(2, 2, 2, 5, 1, matrix.solid(255, 255, 0)); // Draw a yellow line from (2, 2) to (2, 5)

    //draws a magenta rectangle at (3, 3) with width 3 and height 3 using the drawRect method of the matrix object
    // matrix.drawRect(x, y, width, height, color, fill) method is used to draw a rectangle on the matrix.
    matrix.drawRect(3, 3, 3, 3, matrix.solid(255, 0, 255), true); // Draw a magenta rectangle at (3, 3) with width 3 and height 3

    //make sure to call the update method of the matrix object to apply the changes made to the pixel buffer 
    // and display them on the physical LED matrix.
    matrix.update();

    delay(5000); // Wait for 5 seconds to see the changes on the matrix
    matrix.clear(); // Clear the matrix after displaying the shapes

    //ask to make a smiley face using the shapes and pixels methods of the matrix object

    // Draw a yellow circle for the face
    // matrix.drawCircle(center_x, center_y, radius, color, fill) method is used to draw a circle on the matrix.
    matrix.drawCircle(8, 8, 6, matrix.solid(255, 255, 0), false);

    // draw the eyes using setPixel method
    matrix.setPixel(6, 10, matrix.solid(255, 255, 0)); // Left eye
    matrix.setPixel(10, 10, matrix.solid(255, 255, 0)); // Right eye

    // Draw a smile using setPixels
    matrix.setPixel(6, 6, matrix.solid(255, 255, 0));
    matrix.setPixel(7, 5, matrix.solid(255, 255, 0));
    matrix.setPixel(8, 5, matrix.solid(255, 255, 0));
    matrix.setPixel(9, 5, matrix.solid(255, 255, 0));
    matrix.setPixel(10, 6, matrix.solid(255, 255, 0));

    matrix.update(); // Update the matrix to show the smiley face

}

void loop() {

}
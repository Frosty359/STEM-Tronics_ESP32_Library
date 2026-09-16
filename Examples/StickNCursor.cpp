#include <LED_Matrix.h> // import the LED_Matrix library
#include <Joystick.h> // import the Joystick library
#include <MatrixCursor.h> // import the MatrixCursor library
#include <MatrixDrawer.h> // import the MatrixDrawer library
#include <Arduino.h>


LEDMatrix<16, 16, 23> matrix; // Creates a matrix object with a 
                              // 16 width, 16 height, data pin 23
                              // LEDMatrix<width, height, data_pin> objectName;

Joystick joystick(32, 33, 25); // X-axis pin, Y-axis pin, button pin

MatrixCursor cursor(16, 16); // Create a cursor object that uses the matrix dimensions
                             // MatrixCursor(width, height, start_x optional, start_y optional) objectName;

MatrixDrawer drawer(cursor); // creates a drawer for the cursor
                            // MatrixDrawer(cursor)

void moveCursor();

void setup() {
    Serial.begin(115200); //Serial band line to talk to ESP so we can 
                        //see the output in the serial monitor.
    
    matrix.begin(); // Initialize the matrix (gets all the pins ready to talk to the matrix)
    joystick.begin(); // initialize the joystick (gets all the pins ready to talk to the joystick)

}

void loop() {
    //introduce how the loop function of an arduino works
    // aka setup only runs once then the ESP will loop this code forever

    joystick.update(); // Update the joystick state to read the latest values

    //introduce how the joystick works and how to read the values of the joystick
    
    Serial.print("X-axis: ");
    Serial.print(joystick.getX()); // read the x-axis value of the joystick and print it to the serial monitor
    Serial.print(" Y-axis: ");
    Serial.print(joystick.getY()); // read the y-axis value of the joystick and print it to the serial monitor
    Serial.print(" Pressing: ");
    if (joystick.pressing()) {
        Serial.print("Yes"); // if the joystick is being pressed, print "Yes" to the serial monitor
    } else {
        Serial.print("No"); // if the joystick is not being pressed, print "No" to the serial monitor
    }

    //introduce Normalizing the joystick values to a range of -1.0 to 1.0
    Serial.print(" X-axis normalized: ");
    Serial.print(joystick.xNorm()); // read the normalized x-axis value of the joystick
    Serial.print(" Y-axis normalized: ");
    Serial.println(joystick.yNorm()); // read the normalized y-axis value of the joystick

    //now we draw a cursor to control
    cursor.drawPulse(matrix);
    
    //this logic comes later, first we write moveCursor();
    if (joystick.pressed()){
        drawer.selectColor(matrix, joystick); //if button is pressed down we select a color
                                              //.selectColor needs the matrix and joystick passed
    }
    else if (joystick.pressing() && !joystick.pressed()){ // if we are currently pressing and no longer pressed down
                                                          // means we pressed it a second time

        drawer.commitColorAndStartLine(matrix, joystick); // commits the color to the LEDs
    }
    else{ // if we are not pressing we just move
        moveCursor();
    }; 


    //important to update to have the values and LED show and work properly
    matrix.update(); // Update the matrix to show the changes made in the loop function

    delay(100); // Delay for a short period to control the update rate in milliseconds
}

//write a move cursor function that moves the cursor around depending on the joystick input
void moveCursor() {
     if (joystick.xNorm() > 0.5)
    {
        cursor.setX(cursor.x() + 1); // move cursor right from current postion if x input >0.5
                                    //.setX(int) sets the cursor at whatever input
                                    //.x() returns its current position, so we add 1 to its current postion
                                    // and set it there
    }
    else if (joystick.xNorm() < -0.5)
    {
        cursor.setX(cursor.x() - 1); // move cursor left 
    }

    if (joystick.yNorm() > 0.5)
    {
        cursor.setY(cursor.y() + 1); // move cursor up
    }
    else if (joystick.yNorm() < -0.5)
    {
        cursor.setY(cursor.y() - 1); // move cursor down
    }
}
#include <LED_Matrix.h> // import the LED_Matrix library
#include <math.h> // import the math library for calculations
#include <Arduino.h>


LEDMatrix<16, 16, 23> matrix; // Creates a matrix object with a 
                              // 16 width, 16 height, data pin 23
                              // LEDMatrix<width, height, data_pin> objectName;

//function prototypes so the compiler knows what functions are going to be called
void rollDice();
void drawDice1();
void drawDice2();
void drawDice3();
void drawDice4();
void drawDice5();
void drawDice6();

void setup() {
    Serial.begin(115200); //Serial band line to talk to ESP so we can 
                        //see the output in the serial monitor.

    matrix.begin(); // Initialize the matrix (gets all the pins ready to talk to the matrix)

    //uncomment the following line if you want to only roll the dice at startup and not in the loop
    rollDice();

}

void loop() {
    matrix.clear(); // Clear the matrix after displaying the dice face

    rollDice(); // Call the rollDice function to display a random dice face

    matrix.update(); // Update the matrix to show the changes made in the rollDice function

    // Delay for a short period before next roll 
    delay(2000); // Wait for 2 seconds
}

void drawDice1() {
    //calls the matrix object to draw a rectangle
    //draw.Rect(x, y, width, height, color, fill (optional))
    //outline boarder of the dice
    matrix.drawRect(0, 0, 16, 16, matrix.solid(255, 255, 255), false);

    //calls the matrix object to draw a line
    //x1, y1 is starting point and x2, y2 is the ending point of the line
    //draw.Line(x1, y1, x2, y2, thickness, color)
    //draws the number 1 on the dice
    matrix.drawLine(7, 3, 7, 12, 1, matrix.solid(255, 255, 255));
    matrix.drawLine(7, 12, 4, 9, 1, matrix.solid(255, 255, 255));
    matrix.drawLine(4, 3, 10, 3, 1, matrix.solid(255, 255, 255));
}

void drawDice2() {
    matrix.drawRect(0, 0, 16, 16, matrix.solid(255, 255, 255), false);

    // Top horizontal stroke
    matrix.drawLine(5, 12, 10, 12, 1, matrix.solid(255, 255, 255));
    // Top-right vertical down to middle
    matrix.drawLine(10, 8, 10, 12, 1, matrix.solid(255, 255, 255));
    // Middle horizontal stroke
    matrix.drawLine(5, 8, 10, 8, 1, matrix.solid(255, 255, 255));
    // Bottom-left vertical down to base
    matrix.drawLine(5, 3, 5, 8, 1, matrix.solid(255, 255, 255));
    // Bottom horizontal base
    matrix.drawLine(5, 3, 10, 3, 1, matrix.solid(255, 255, 255));
}

void drawDice3() {
    matrix.drawRect(0, 0, 16, 16, matrix.solid(255, 255, 255), false);

    // Top horizontal stroke
    matrix.drawLine(5, 12, 10, 12, 1, matrix.solid(255, 255, 255));
    // Middle horizontal stroke
    matrix.drawLine(5, 8, 10, 8, 1, matrix.solid(255, 255, 255));
    // Bottom horizontal stroke
    matrix.drawLine(5, 3, 10, 3, 1, matrix.solid(255, 255, 255));
    // Right vertical wall connecting top to bottom
    matrix.drawLine(10, 3, 10, 12, 1, matrix.solid(255, 255, 255));
}

void drawDice4() {
    matrix.drawRect(0, 0, 16, 16, matrix.solid(255, 255, 255), false);

    // Left vertical stroke (top to bottom)
    matrix.drawLine(5, 7, 5, 12, 1, matrix.solid(255, 255, 255));
    // Middle horizontal crossbar
    matrix.drawLine(5, 7, 10, 7, 1, matrix.solid(255, 255, 255));
    // Full right vertical stroke
    matrix.drawLine(10, 3, 10, 12, 1, matrix.solid(255, 255, 255));
}

void drawDice5() {
    matrix.drawRect(0, 0, 16, 16, matrix.solid(255, 255, 255), false);

    // Top horizontal stroke
    matrix.drawLine(5, 12, 10, 12, 1, matrix.solid(255, 255, 255));
    // Top-left vertical down to middle
    matrix.drawLine(5, 8, 5, 12, 1, matrix.solid(255, 255, 255));
    // Middle horizontal stroke
    matrix.drawLine(5, 8, 10, 8, 1, matrix.solid(255, 255, 255));
    // Bottom-right vertical down to base
    matrix.drawLine(10, 3, 10, 8, 1, matrix.solid(255, 255, 255));
    // Bottom horizontal base
    matrix.drawLine(5, 3, 10, 3, 1, matrix.solid(255, 255, 255));
}

void drawDice6() {
    matrix.drawRect(0, 0, 16, 16, matrix.solid(255, 255, 255), false);

    // Top horizontal stroke
    matrix.drawLine(5, 12, 10, 12, 1, matrix.solid(255, 255, 255));
    // Full left vertical stroke
    matrix.drawLine(5, 3, 5, 12, 1, matrix.solid(255, 255, 255));
    // Middle horizontal stroke
    matrix.drawLine(5, 8, 10, 8, 1, matrix.solid(255, 255, 255));
    // Bottom-right vertical down to base
    matrix.drawLine(10, 3, 10, 8, 1, matrix.solid(255, 255, 255));
    // Bottom horizontal base
    matrix.drawLine(5, 3, 10, 3, 1, matrix.solid(255, 255, 255));
}

void rollDice() {
    int roll = random(1, 7); // Generate a random number between 1 and 6
    
    // Call the corresponding function to draw the dice face based on the roll
    if (roll == 1) {
        drawDice1();
    } else if (roll == 2) {
        drawDice2();
    } else if (roll == 3) {
        drawDice3();
    } else if (roll == 4) {
        drawDice4();
    } else if (roll == 5) {
        drawDice5();
    } else if (roll == 6) {
        drawDice6();
    }
}
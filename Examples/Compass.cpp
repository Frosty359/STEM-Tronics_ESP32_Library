#include <LED_Matrix.h> // import the LED_Matrix library
#include <IMU.h> // import the IMU library
#include <Arduino.h>

//introduce global variables
const int WIDTH = 16;
const int HEIGHT = 16;

LEDMatrix<WIDTH, HEIGHT, 23> matrix; // Creates a matrix object with a 
                              // 16 width, 16 height, data pin 23
                              // LEDMatrix<width, height, data_pin> objectName;

IMU imu(19, 21); // Creates a IMU object that has the SDA pin on 19 and
                 // SCL pin on 21
                 // IMU objectName(SDA pin, SCL pin);

void setup() {
    Serial.begin(115200); //Serial band line to talk to ESP so we can 
                        //see the output in the serial monitor.

    matrix.begin(); // Initialize the matrix (gets all the pins ready to talk to the matrix)
    imu.begin(); // initializes the IMU (gets the pins ready to communicate and calibrates)
}

void loop() {

    // have the kids print out the values of pitch roll and yaw.
    // discuss how these can be used to tell the orientation of the IMU
    // discuss how Yaw uses the magnetic field to tell where the IMU is pointing\
    // and how we can use that as a heading (pointer) for our compass
    Serial.print("IMU Pitch: ");
    Serial.println(imu.getPitch());
    Serial.print("IMU Roll: ");
    Serial.println(imu.getRoll());
    Serial.print("IMU Yaw: ");
    Serial.println(imu.getYaw());

    // Have the kids create a custom background for the compass needle
    float centerX = (WIDTH - 1) / 2; // center x value of the matrix
    float centerY = (HEIGHT - 1) / 2; // center y value of the matrix
    float outerR = WIDTH / 2; // radius of center to edge of matrix

    // Draw background
    // I use circles here
    // matrix.drawCircle(center x, center y, radius, color);
    // let the kids do whatever they like
    matrix.drawCircle(centerX, centerY, outerR, matrix.solid(110, 110, 110), true);
    matrix.drawCircle(centerX, centerY, outerR, matrix.solid(40, 40, 40), false);
    matrix.drawCircle(centerX, centerY, outerR * 0.62f, matrix.solid(20, 20, 20), true);

    // next we draw the needle pointing to north using the yaw as we dicussed earlier
    float heading = imu.getYaw(); // this is the head of the needle (where its pointing)
    float needleLength = outerR * 0.8; // the length of the needle (i made it a bit smaller than the background)

    // while the Yaw gives us the IMU position in relation to the magnetic field
    // it isnt completely straight on, there might be an offset.
    // we can find the offset using a real compass (like on the phone)
    // for me the offset was about 15 degrees;
    // this is trial and error
    float needleAngle = heading + 15;

    //Now we can use the drawLineAngle function to draw the needle.
    //Since Yaw gives us the angle of the IMU, its as simple as passing it to the function
    // matrix.drawLineAngle(start point x, start point y, angle of line, length of line, thickness, color);
    matrix.drawLineAngle(centerX, centerY, needleAngle, needleLength, 1.0f, matrix.solid(200, 0, 0));

    imu.update(); // call IMU update to update the values
    imu.update(); // you have to call it twice becuase the library is weird dont ask (not my library but the one it depends on)
    matrix.update(); // update the matrix to draw
}
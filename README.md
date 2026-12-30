# STEM-Tronics ESP-32 Library

A library of C++ code and classes that helps new programmers, ages 8–18, learn to code on an **ESP-32** and peripherals like LED matrices, joysticks, IMUs, motors and servos.

Students use these building blocks to make things they can see, steer and launch: drawing an avatar on an LED matrix, building a ping pong ball catapult or launcher, and more. Example code with detailed explanations shows how to use the library.

Built with **C++** and **PlatformIO**.

## What's Inside

- **`src/`: the library.** Classes for working with the hardware and creating things with it.
- **`Examples/`: learn by doing.** Programs that show how to use the library, with detailed explanations over the code.

## The Library

| Category | Files |
| --- | --- |
| Hardware | `LED_Matrix.h`, `Joystick.h`, `IMU.h` |
| Drawing and graphics | `MatrixDrawer.h`, `MatrixAvatar.h`, `MatrixCursor.h`, `ChristmasLights.h` |
| Activities | `MatrixCompass.h`, `MatrixMaze.h`, `Navi.h` |

## Examples

| Example | What you can explore |
| --- | --- |
| `Avatar` | Drawing an avatar on the LED matrix |
| `Smiley` | Drawing a smiley face |
| `ChristmasLights` | Creating holiday light patterns |
| `StickNCursor` | Moving a cursor with a joystick |
| `Compass` | Showing a compass on the matrix |
| `diceRoll` | Making a digital die |
| `Catapult` | Launching a ping pong ball with a servo |
| `Launcher` | Launching a ping pong ball with motors |

## See What You Can Build

These are just a few of the many things you can make with the library.

### LED Fairy
An animated, color-changing fairy on an LED matrix.

<p align="center">
  <img src="media/led-fairy.gif" alt="Animated fairy changing colors on an LED matrix" width="360">
</p>

### Ping Pong Ball Catapult
A popsicle-stick and rubber-band catapult, released by a servo and triggered from a joystick.

<p align="center">
  <img src="media/catapult.gif" alt="Joystick-triggered catapult launching a ping pong ball" width="360">
</p>

### Ping Pong Ball Launcher
A twin-motor flywheel launcher that flings a ball fed in by hand.

<p align="center">
  <img src="media/launcher.gif" alt="Twin flywheel launcher firing a ping pong ball" width="640">
</p>

## Getting Started

1. Install [VS Code](https://code.visualstudio.com/) and the [PlatformIO extension](https://platformio.org/install/ide?install=vscode).
2. Clone this repository and open the folder in VS Code.
3. Pick a file in `Examples/`, read through its explanations, and copy the code into `src/main.cpp`.
4. Connect your ESP-32 by USB and click **Upload** in PlatformIO.
5. Experiment: change the code, upload again and see what happens.

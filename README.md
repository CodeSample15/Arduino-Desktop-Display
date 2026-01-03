# See-Through-Screen Desktop Info

> Windows only :(

> Built using an Arduino Nano 33 IOT, a SparkFun see-through screen, and a simple Python script.

<img src="images/preview1.jpg" width=300/>

This was a project I made in 2022 that I just remembered to upload to GitHub. I used some components that I had lying around to make a little display to show me some information about my desktop.

At the time of making this project, I was only using a single-monitor setup, so having a little tiny display I could control via a Python script made it so that I could display useful information about my computer when playing full-screened games. 

<img src="images/preview2.jpg" width=300/>

The project has multiple different modes, such as `clock` and `resource usage monitor`. The mode can be selected by interacting with the app's icon located in the Windows system tray when running.

## Running instructions:

1. Wire the SparkFun Transparent Graphical OLED Breakout board to the Arduino
2. Load the `DesktopDisplay.ino` code to the microcontroller
3. Plug in the microcontroller to your (Windows) computer
4. Run the `Main.py` Python script

Information (selected mode, time, resource usage, etc) is sent via the serial port of the Arduino through the Python script.
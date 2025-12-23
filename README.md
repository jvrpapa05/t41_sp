# Teensy 4.1 Serial Passthrough Debug Tool

Routes USB Serial to any of the 8 hardware UARTs (Serial1-Serial8) with runtime port selection and baud rate configuration.

Commands (press '~' to enter command mode):
  p1-p8  : Select serial port 1-8
  b<rate>: Set baud rate (e.g., b115200, b9600)
  s      : Show current status
  h      : Show help
  x      : Exit command mode

Default: Serial1 at 115200 baud

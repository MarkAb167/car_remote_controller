# car_remote_controller
PET Project based on ESP-32() and 4-axis joystick. This microcontroller recive power signals from joystick, transform signals value to correct value for our [RP-2040 microcontroller](https://github.com/MarkAb167/rp2040-car-controller) and send it over ESP NOW to another [ESP-32 microcontroller](https://github.com/MarkAb167/esp32_car_controller/tree/main) based on the car. 

- **X-axis** controls the car's speed and direction of movement (forward or backward).
- **Y-axis** controls the steering direction and turning intensity.
- **Z-axis** adjusts the steering sensitivity coefficient.
- **And there is one button.**

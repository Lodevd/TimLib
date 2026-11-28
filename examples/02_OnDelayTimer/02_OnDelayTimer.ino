/*
 On Delay timer

 The timer will be ready (return true) after the delay has passed.
 The delays starts when then trigger input is high. 
 When the trigger input falls to False, the delay time is reset to 0ms. (Will need to start all over.)

 This example is for the aruino uno or other bords with a build in led. 'LED_BUILTIN'
 Connect a button between the 'BUTTON_PIN' and GND. 
 The button is debounced, see the 01_DebounceTimer example.

 Created  4 Jan 2026
 by Lode Van Dyck
*/

#include <TimLib.h>

#define BUTTON_PIN 2       // Change this to the pin you will be using. 

// Not every board defines LED_BUILTIN (for example a generic ESP32 board).
// If yours does not, set the pin your led is connected to here.
#ifndef LED_BUILTIN
  #define LED_BUILTIN 13
#endif

// Debounce timer for the button. (see the 01_DebounceTimer example)
OnDelayTimer debounce(30);

bool buttonPushed();

// Create an instance of an on delay timer, with 2000ms delay. 
OnDelayTimer odt(2000);     // On delay time setpoint set to 2000ms.
// OnDelayTimer odt;        // No initial setpoint. 

void setup() {
  // initialize digital pin LED_BUILTIN as an output.
  pinMode(LED_BUILTIN, OUTPUT);
  // input pin to trigger the timer. 
  pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void loop() {
  
    // The led will turn on 2 seconds after the button is pushed.
    // It turns off imediatly when the button is released. 
    digitalWrite(LED_BUILTIN, odt.run(buttonPushed()));

    // You can also specify the on delay time while calling run. 
    // uint32_t setpoint = 5000; // 5 seconds. 
    // digitalWrite(LED_BUILTIN, odt.run(buttonPushed(), setpoint));

    // elapsed() returns how long the timer is running: here how long the button is pushed so far.
    // It stops at 2000ms once the led is on, and is 0 again when the button is released.
    // uint32_t pushedTime = odt.elapsed();

}

bool buttonPushed(){
    // When the button is pushed the pin is pulled to the GND and has value FALSE.
    // The debounce timer filters out the contact bounce of the button. (see the 01_DebounceTimer example)
    // Call this function only once per loop, the debounce timer needs to run on every loop.
    return debounce.run(!digitalRead(BUTTON_PIN));
}

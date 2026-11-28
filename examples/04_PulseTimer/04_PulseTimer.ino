/*
 Pulse timer

 The timer will give a fixed length pulse starting on the positive edge of the trigger signal. 
 The input signal can be longer or shorter then the pulse time. 
 A second positive edge while the pulse is active will not increase the pulse length.  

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

// Create an instance of an pulse timer, with 5000ms delay. 
PulseTimer  pt(5000);     // Pulse time setpoint set to 5000ms.
// PulseTimer  pt;        // No initial setpoint. 

void setup() {
  // initialize digital pin LED_BUILTIN as an output.
  pinMode(LED_BUILTIN, OUTPUT);
  // input pin to trigger the timer. 
  pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void loop() {
  
    // Independant of how long the button is pushed, the led will be on for 5 seconds;
    digitalWrite(LED_BUILTIN, pt.run(buttonPushed()));

    // You can also specify the pulse time while calling run. 
    // uint32_t setpoint = 5000; // 5 seconds. 
    // digitalWrite(LED_BUILTIN, pt.run(buttonPushed(), setpoint));

    // elapsed() returns how long the pulse is on so far.
    // When the pulse ends it stays at 5000ms while the button is still pushed, otherwise it is 0 again.
    // uint32_t pulseTime = pt.elapsed();

}

bool buttonPushed(){
    // When the button is pushed the pin is pulled to the GND and has value FALSE.
    // The debounce timer filters out the contact bounce of the button. (see the 01_DebounceTimer example)
    // Call this function only once per loop, the debounce timer needs to run on every loop.
    return debounce.run(!digitalRead(BUTTON_PIN));
}

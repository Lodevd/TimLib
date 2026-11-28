/*
 Debounce timer

 Read this example first: all other examples with a button use the same debounce.

 A mechanical button does not switch cleanly. When you push or release it, the contacts
 bounce for a few milliseconds and the input switches on and off many times.
 For your code that looks like many very short button pushes.

 An OnDelayTimer is a simple and good debounce:
 it only returns true after the button is pushed for an uninterrupted time (here 30ms).
 - Pushing:   every bounce resets the delay, so the output only becomes true once the contacts are stable.
 - Releasing: the output becomes false immediately, the short bounces while releasing
              are too short to make it true again.
 A debounce time of 20 to 50ms works for most buttons.

 This example toggles the led on every push of the button.
 Toggling makes bouncing easy to see: with a bouncing button the led sometimes does not change,
 because it was toggled an even number of times.

 This example is for the arduino uno or other boards with a built in led. 'LED_BUILTIN'
 Connect a button between the 'BUTTON_PIN' and GND.

 Created  28 Nov 2026
 by Lode Van Dyck
*/

#include <TimLib.h>

#define BUTTON_PIN 2       // Change this to the pin you will be using.

// Not every board defines LED_BUILTIN (for example a generic ESP32 board).
// If yours does not, set the pin your led is connected to here.
#ifndef LED_BUILTIN
  #define LED_BUILTIN 13
#endif

// Create an instance of an on delay timer, used as debounce timer.
OnDelayTimer debounce(30);    // The button must be pushed for 30ms without interruption.

bool previousButtonPushed = false;
bool ledOn = false;

void setup() {
  // initialize digital pin LED_BUILTIN as an output.
  pinMode(LED_BUILTIN, OUTPUT);
  // input pin for the button.
  pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void loop() {

  // When the button is pushed the pin is pulled to the GND and has value FALSE.
  bool rawButton = !digitalRead(BUTTON_PIN);

  // Debounce the button.
  // Important: call run() on every loop, the timer needs to see every change of the input.
  bool buttonPushed = debounce.run(rawButton);

  // Want to see the bouncing yourself? Replace the line above with:
  // bool buttonPushed = rawButton;

  // Positive edge: the button was not pushed in the previous loop, but it is now.
  if(buttonPushed && !previousButtonPushed){
    ledOn = !ledOn;
    digitalWrite(LED_BUILTIN, ledOn);
  }
  previousButtonPushed = buttonPushed;

}

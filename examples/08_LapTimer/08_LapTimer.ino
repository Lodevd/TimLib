/*
 Lap timer

 This returns te passed time since the last call. 
 For example to analyze code execution times. 

 Connect a button between the 'BUTTON_PIN' and GND. 
 The button is debounced, see the 01_DebounceTimer example.

 Created  4 Jan 2026
 by Lode Van Dyck
*/

#include <TimLib.h>

#define BUTTON_PIN 2       // Change this to the pin you will be using. 

bool previousButtonPushed; 
// Debounce timer for the button. (see the 01_DebounceTimer example)
OnDelayTimer debounce(30);

bool buttonPushed();

// Create an instance of a lap timer.
LapTimer lt;

void setup() {
  // Input pin to trigger the timer. 
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Serial to output the measured times. 
  Serial.begin(9600);
}

void loop() {
  
  // Prints the time between button pushes.
  // First push will print value 0 because there is no reference time yet. 
  bool bp = buttonPushed();
  if(!previousButtonPushed & bp){
    Serial.println(lt.lap());
  }
  previousButtonPushed = bp;

  // elapsed() returns the time since the previous lap, without starting a new lap.
  // uint32_t currentLapTime = lt.elapsed();

}

bool buttonPushed(){
    // When the button is pushed the pin is pulled to the GND and has value FALSE.
    // The debounce timer filters out the contact bounce of the button. (see the 01_DebounceTimer example)
    // Call this function only once per loop, the debounce timer needs to run on every loop.
    return debounce.run(!digitalRead(BUTTON_PIN));
}

/*
 Interval timer

 This timer gives a 1 cycle pulse output (return true) and imediatly restarts. 
 This way you can execute code at a fixed time interval.

 The timer stays on schedule: each new interval starts where the previous one ended,
 so small delays in loop() do not add up over time.

 IMPORTANT: the interval time must be longer than the loop time (the time between two run() calls).
 If run() is not called for longer than one interval, the timer catches up: it returns true
 on several run() calls in a row, once for every missed interval (bursting).

 Created  4 Jan 2026
 by Lode Van Dyck
*/

#include <TimLib.h>

// Create an instance of an interval timer, with 5000ms interval. 
IntervalTimer it(5000);     // Setpoint set to 5000ms.
// IntervalTimer it;        // No initial setpoint. 

void setup() {
  // Serial to create some output. 
  Serial.begin(9600);
}

void loop() {
  
  // Every 5 seconds a line will be printed. 
  if(it.run()){
    Serial.println("This line is printed every 5 seconds.");
  }

  // You can control the running of the timer.
  // bool trigger; 
  // if(it.run(trigger))

  // And you can change the interval while running
  // uint32_t setpoint = 5000;
  // if(it.run(trigger, setpoint))

  // elapsed() returns the time passed in the current interval, from 0 up to the interval time.
  // uint32_t timeInInterval = it.elapsed();

  // See the bursting for yourself: uncomment the 5 lines below.
  // After 6 seconds the loop is blocked once for 12 seconds, that is longer than the interval (5 seconds).
  // When the loop continues, 2 lines are printed right after each other because the timer catches up the missed intervals.
  // After that the timer is back on its 5 second schedule.
  // static bool blocked = false;
  // if(!blocked && millis() > 6000){
  //   delay(12000);
  //   blocked = true;
  // }

}

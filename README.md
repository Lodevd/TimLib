# TimLib
Library with different timers for the arduino framework.

Timers in this library:
  - On delay timer 
  - Off delay timer
  - Pulse timer
  - Pauseable timer
  - Interval timer
  - Lap timer
  - Cycle timer
  - Stop watch timer

## Getting started ##

The [examples](examples) folder has a complete example for each timer, numbered in reading order.
Start with **01_DebounceTimer**: all other examples with a button use the same debounce.

## Usage rules ##

All timers work without `delay()`, interrupts or hardware timers: you call them from `loop()` and they check `millis()`.
That way you can use as many timers next to each other as you want. Keep these rules in mind:

1. **Call `run()` on every loop, not only inside an `if`.**
   The timers react to changes of the trigger, so they need to see every change.
   For example: a pulse timer only gives a new pulse after it has seen the trigger become false,
   and an off delay timer only starts its delay when `run(false)` is actually called.
   ```C++
   // Wrong: the timer does not see the trigger becoming false.
   if(buttonPushed){
     led = myTimer.run(buttonPushed);
   }

   // Right: run() is called on every loop.
   led = myTimer.run(buttonPushed);
   ```
2. **Use one timer object for each job.** Sharing one timer between two parts of your code mixes up their states.
3. **A timer is as accurate as your loop.** A timer can only react when it is called, so with a `loop()` time of 50ms a timer can be up to 50ms late.
   Avoid `delay()` and other blocking code in `loop()`. For the interval timer the loop time must also be shorter than the interval, see [Interval timer](#interval-timer).
4. **All times are in milliseconds**, the longest time is 49 days.

## Timers ##

Below are short snippets of the basics you need to know to use the timers.

Every timer with a setpoint also has `elapsed()`: it returns how much time has passed (in ms), without changing the timer.
Use it for example to show a countdown or progress on a display.

### Debounce timer ###

A mechanical button does not switch cleanly: when you push or release it, the contacts bounce for a few milliseconds.
For your code that looks like many very short button pushes.
An on delay timer with a short delay is a simple and good debounce: it only returns true after the button is pushed without interruption for the delay time.

```C++
OnDelayTimer debounce(30);   // The button must be pushed for 30ms without interruption.

// Call this on every loop.
bool buttonPushed = debounce.run(!digitalRead(BUTTON_PIN));
```

A debounce time of 20 to 50ms works for most buttons. See the 01_DebounceTimer example.

### On delay timer ###

The timer will be ready (return true) after the delay has passed.
The delays starts when then trigger input is high. 
When the trigger input falls to False, the delay time is reset to 0ms. (Will need to start all over.) 

```C++
bool trigger;
bool result;

// fixed setpoint 
OnDelayTimer myTimer(2000);   // On delay time setpoint set to 2000ms.
result = myTimer.run(trigger);

// Dynamic setpoint 
OnDelayTimer myTimer;         // No initial setpoint.
uint32_t setpoint = 5000; // 5 seconds. 
result = myTimer.run(trigger, setpoint);

// Time since the trigger became true. Stops at the delay time once ready, 0 while the trigger is false.
uint32_t time = myTimer.elapsed();
```

### Off delay timer ###

The timer will be ready (return true) while running (trigger = true) and during the delay after. 

```C++
bool trigger;
bool result;

// fixed setpoint 
OffDelayTimer myTimer(2000);   // Off delay time setpoint set to 2000ms.
result = myTimer.run(trigger);

// Dynamic setpoint 
OffDelayTimer myTimer;         // No initial setpoint.
uint32_t setpoint = 5000;  // 5 seconds. 
result = myTimer.run(trigger, setpoint);

// Time since the trigger became false. Stops at the delay time once ready, 0 while the trigger is true.
uint32_t time = myTimer.elapsed();
```

### Pulse timer ###

The timer will give a fixed length pulse starting on the positive edge of the trigger signal. 
The input signal can be longer or shorter then the pulse time. 
A second positive edge while the pulse is active will not increase the pulse length.  

```C++
bool trigger;
bool result;

// fixed setpoint 
PulseTimer myTimer(2000);   // Pulse time setpoint set to 2000ms.
result = myTimer.run(trigger);

// Dynamic setpoint 
PulseTimer myTimer;         // No initial setpoint.
uint32_t setpoint = 5000;  // 5 seconds. 
result = myTimer.run(trigger, setpoint);

// Time since the pulse started. Stops at the pulse time while the trigger is still true, otherwise 0 after the pulse.
uint32_t time = myTimer.elapsed();
```

### Pauseable timer ###

The timer runs while the run trigger is high. 
When the trigger is false the timer pauses and continues when the trigger is high again. 
When the timer reaches the setpoint it stops timing and returns true. 
The timer keeps returning true until it receives a reset command. 

```C++
bool trigger;
bool result;

// fixed setpoint 
PauseTimer myTimer(2000);   // Pulse time setpoint set to 2000ms.
result = myTimer.run(trigger);

// Dynamic setpoint 
PauseTimer myTimer;         // No initial setpoint.
uint32_t setpoint = 5000;  // 5 seconds. 
result = myTimer.run(trigger, setpoint);

// This timer nees to be reset when its ready. 
myTimer.reset();

// Total time the trigger was true, paused time not included. Stops at the setpoint once ready, 0 after reset().
uint32_t time = myTimer.elapsed();
```

### Interval timer ###

This timer gives a 1 cycle pulse output (return true) and imediatly restarts. 
This way you can execute code at a fixed time interval.

The timer stays on schedule: each new interval starts where the previous one ended (not when `run()` was called), so small delays in `loop()` do not add up over time.

> **Important:** the interval time must be longer than the loop time (the time between two `run()` calls).
> If `run()` is not called for longer than one interval (slow loop, `delay()`, blocking code, or a shorter interval set while running), the timer catches up: it returns true on several `run()` calls in a row, once for every missed interval (**bursting**), until it is back on schedule.
>
> Example: interval 1000 ms, `loop()` is blocked for 3500 ms. The next 3 calls of `run()` all return true, then the timer is back on its 1000 ms schedule.

```C++
bool trigger;

// fixed setpoint 
IntervalTimer myTimer(2000);   // Pulse time setpoint set to 2000ms.
if(myTimer.run(trigger)){
  // code to execute at an interval here. 
}

// If you do not need a trigger but just run constantly. 
if(myTimer.run()){
  // code to execute at an interval here. 
}

// Dynamic setpoint 
IntervalTimer myTimer;         // No initial setpoint.
uint32_t setpoint = 5000;  // 5 seconds. 
if(myTimer.run(trigger, setpoint)){
  // code to execute at an interval here. 
}

// Time passed in the current interval, from 0 up to the interval time. (0 while the trigger is false)
uint32_t time = myTimer.elapsed();

```

### Lap timer ###

This returns te passed time since the previous call. 
For example to analyze code execution times. 

```C++

LapTimer myTimer;

// In your code call lap() to know how much time has passed since the previous lap. 
uint32_t lapTimer = myTimer.lap();

// Time since the previous lap, without starting a new lap.
uint32_t time = myTimer.elapsed();

```

### Cycle timer ###

An extension of LapTimer. 
It keeps track of the last and maximum duration of a repeating cycle. For example loop().

```C++

CycleTimer myTimer;

// Somewhere in the cyle call this.
myTimer.cycleTriger();

// Whenever you want to analyze the cycle time you can use 
uint32_t time;
time = myTimer.lastTime();
// And/or
time = myTimer.maxTime();

// To reset the max value. 
myTimer.reset();

```

### Stop watch timer ###

Start the timer at a sertain point. 
Then read out the passed time since start. 
You can read out the passed time as manny times as needed. 
The timer can be restarted and stoped. 

```C++

StopWatch myTimer;

// To start
myTimer.start();    // Only works when stopped
// Or 
myTimer.restart();    // Always works

// Whatch what time has passed since start
uint32_t time;
time = myTimer.watch();

// And to stop 
myTimer.stop()

```

## Recipes ##

The basic timers can be combined for many common jobs.

| Goal | How |
|---|---|
| Debounced button | `OnDelayTimer` with 20 to 50ms on the button input. See [Debounce timer](#debounce-timer). |
| Long press | `OnDelayTimer` on the (debounced) button: true after the button is held for e.g. 1 second. |
| Light stays on for 2 minutes after the last motion | `OffDelayTimer` on the motion sensor. Every new motion restarts the delay. |
| Timeout: alarm when there is no signal for 5 seconds | `OnDelayTimer` on `!signalReceived`. |
| Fixed length output on a button push | `PulseTimer`: e.g. a door opener that stays on for 3 seconds, however long the button is pushed. |
| Do something every 10 seconds | `IntervalTimer`, e.g. read a sensor or send data. |
| Blink with different on and off times | `IntervalTimer` for the period (e.g. 1000ms) and a `PulseTimer` for the on time (e.g. 100ms), triggered by the interval timer. |
| Service alarm after a pump has run for 100 hours in total | `PauseTimer` with the pump running as trigger. |
| Measure how long something takes | `StopWatch`: `restart()` at the start, `watch()` at the end. |
| Find the slowest pass of `loop()` | `CycleTimer`: call `cycleTriger()` once per loop and read `maxTime()`. |

Example: blink with 100ms on and 900ms off.

```C++
IntervalTimer period(1000);    // Starts a flash every 1000ms.
PulseTimer    flash(100);      // Every flash is 100ms long.

void loop() {
  // The interval timer gives a true for 1 loop, that starts the pulse timer.
  digitalWrite(LED_BUILTIN, flash.run(period.run()));
}
```

## License ##

TimLib is free software: you can redistribute it and/or modify it under the terms
of the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version.

TimLib is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with TimLib
(see the [LICENSE](LICENSE) file). If not, see <https://www.gnu.org/licenses/>.
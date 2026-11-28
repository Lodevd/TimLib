/* Copyright 2026 Lode Van Dyck
 *
 * This file is part of TimLib.
 *
 * TimLib is free software: you can redistribute it and/or modify it under the terms
 * of the GNU General Public License as published by the Free Software Foundation,
 * either version 3 of the License, or (at your option) any later version.
 *
 * TimLib is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 * PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with TimLib.
 * If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef TIM_LIB_H
#define TIM_LIB_H

#include <Arduino.h>

// All folowing timers use millis() as source for keeping time.
// The time keeping interval is milliseconds.
// The time keeping limit is the Max value of uint32_t.
// Actual overflow hapens at 49 days, 17 hours, 2 minutes, 47 seconds and 295 miliseconds
// To have some safety buffer, overflow is triggerd at 49 days (17 hours before it actualy occurs.)
#define OVERFLOW_VALUE 4233600000   //49 days in milliseconds 

enum class tmrState : uint8_t{
  idle = 0,
  paused = 1,
  running = 2,
  ready = 3,
  overflow = 10
};

// Base timer in milliseconds.
// Counts time from the moment it was started.
// Can be used on its own but also to be inherited for timers with a more specific application.
class TimerMs {
  private:
    tmrState _state = tmrState::idle;   // State of the timer.

  protected:
    /**
     * @brief The timeRef property stores different values depending on the state of the timer.
     * while paused :   Stores the already elapsed time while running.
     * while overflow : Stores the OVERFLOW_VALUE
     * while running :  Stores the reference millis() value to calculate the elapsed time. 
     * while idle :     Stores 0.
     * while ready :    Stores the elapsed time the moment the timer was ready. 
     */
    uint32_t timeRef = 0;     // Start time while running, or elapsed time while paused.
    void ready();             // Changes the state to ready. (only to be used by other timer classes inheriting this class.)
    // Goes to ready state once the elapsed time reached the setpoint. Reads millis() only once.
    // One shared function for all timers, so every run() stays small. (only to be used by other timer classes inheriting this class.)
    void readyAfter(uint32_t setpoint_ms) __attribute__((noinline));

    // Constructor that starts the timer in a given state. (only to be used by other timer classes inheriting this class.)
    constexpr TimerMs(tmrState state, uint32_t timeRef) : _state(state), timeRef(timeRef) {}

  public:
    // The constructors are constexpr: global timers are set up at compile time, no startup code is needed.
    constexpr TimerMs() {}    // Constructor, the timer starts in idle state.
    uint32_t elapsedTime();   // Get the elapsed time.
    void stop();              // Stop the timer or clear the overflow error. (puts the timer in idle state)
    void pause();             // Pause the timer. 
    void start();             // Start the timer from idle or paused state. (Does nothing when the timer is already running.) 
    void restart();           // To restart a running timer from 0 ms. (Will work from anny state the timer is in.)
    tmrState state() const { return _state; }   // Get the timer state.
};

// The timer will be ready (return true) after the delay has passed.
// The delays starts when then trigger input is high. 
// When the trigger input falls to False, the delay time is reset to 0ms. (Will need to start all over.) 
class OnDelayTimer : private TimerMs{
  private:
    uint32_t delayTime_ms = 0;

  public:
    constexpr OnDelayTimer() {}
    constexpr OnDelayTimer(uint32_t delayTime_ms) : delayTime_ms(delayTime_ms) {}
    bool run(bool trigger);
    bool run(bool trigger, uint32_t delayTime_ms){ this->delayTime_ms = delayTime_ms; return run(trigger); }
    using TimerMs::restart;   // Restart the delay timer. 
    uint32_t elapsed(){ return elapsedTime(); }   // Time since the trigger became true. Stops at the delay time once ready, 0 while the trigger is false.
};

// The timer will be ready (return true) while running (trigger = true) and during the delay after. 
class OffDelayTimer : private TimerMs{
  private:
    uint32_t delayTime_ms = 0;

  public:
    // The timer starts in ready state, so it does not give an output on program startup.
    constexpr OffDelayTimer() : TimerMs(tmrState::ready, 0) {}
    constexpr OffDelayTimer(uint32_t delayTime_ms) : TimerMs(tmrState::ready, 0), delayTime_ms(delayTime_ms) {}
    bool run(bool trigger);
    bool run(bool trigger, uint32_t delayTime_ms){ this->delayTime_ms = delayTime_ms; return run(trigger); }
    using TimerMs::stop;        // Early stop (return false) of the timer. 
    uint32_t elapsed(){ return elapsedTime(); }   // Time since the trigger became false. Stops at the delay time once ready, 0 while the trigger is true.
};

// The timer will give a fixed length pulse starting on the positive edge of the trigger signal. 
// The input signal can be longer or shorter then the pulse time. 
// A second positive edge while the pulse is active will not increase the pulse length.  
class PulseTimer : private TimerMs{
  private:
    uint32_t pulseTime_ms = 0;

  public:
    constexpr PulseTimer() {}
    constexpr PulseTimer(uint32_t pulseTime_ms) : pulseTime_ms(pulseTime_ms) {}
    bool run(bool trigger);
    bool run(bool trigger, uint32_t pulseTime_ms){ this->pulseTime_ms = pulseTime_ms; return run(trigger); }
    using TimerMs::stop;    // Early stopping the pulse signal. 
    uint32_t elapsed(){ return elapsedTime(); }   // Time since the pulse started. Stops at the pulse time, 0 again once the trigger is false after the pulse.
};

// The timer runs while the run trigger is high. 
// When the trigger is false the timer pauses and continues when the trigger is high again. 
// When the timer reaches the setpoint it stops timing and returns true. 
// The timer keeps returning true until it receives a reset command. 
class PauseTimer : private TimerMs{
  private:
    uint32_t setpointTime_ms = 0;

  public:
    constexpr PauseTimer() {}
    constexpr PauseTimer(uint32_t setpointTime_ms) : setpointTime_ms(setpointTime_ms) {}
    bool run(bool trigger);
    bool run(bool trigger, uint32_t setpointTime_ms){ this->setpointTime_ms = setpointTime_ms; return run(trigger); }
    void reset() { stop(); }   // Reset the timer, it stops returning true.
    uint32_t elapsed(){ return elapsedTime(); }   // Total time the trigger was true, paused time not included. Stops at the setpoint once ready, 0 after reset().
};

/**
 * @brief This timer gives a 1 cycle pulse output (return true) and imediatly restarts. 
 * This way you can execute code at a fixed time interval.
 *
 * The timer stays on schedule: each new interval starts where the previous one ended (not when run() was called),
 * so small delays in loop() do not add up over time.
 *
 * IMPORTANT: the interval time must be longer than the loop time (the time between two run() calls).
 * If run() is not called for longer than one interval (slow loop, delay(), blocking code, or a shorter
 * interval set while running), the timer catches up: it returns true on several run() calls in a row,
 * once for every missed interval (bursting), until it is back on schedule.
 */
class IntervalTimer : private TimerMs{
  private:
    uint32_t intervalTime_ms = 0;

  public:
    constexpr IntervalTimer() {}
    constexpr IntervalTimer(uint32_t intervalTime_ms) : intervalTime_ms(intervalTime_ms) {}
    bool run(bool trigger);
    bool run(bool trigger, uint32_t intervalTime_ms){ this->intervalTime_ms = intervalTime_ms; return run(trigger); }
    bool run(){ return run(true); }
    uint32_t elapsed(){ return elapsedTime(); }   // Time passed in the current interval. (0 while the trigger is false)
};

/**
 * @brief This returns te passed time since the previous call. 
 * For example to analyze code execution times. 
 */
class LapTimer : private TimerMs{
  private:

  public:
    constexpr LapTimer() {}
    uint32_t lap();   //returns the passed time since the previous call. 
    uint32_t elapsed(){ return elapsedTime(); }   // Time passed since the previous lap() call, without starting a new lap.
};

/**
 * @brief An extension of LapTimer. 
 * It keeps track of the last and maximum duration of a repeating cycle. For example loop().
 * 
 */
class CycleTimer : private LapTimer{
  private:

    uint32_t max = 0;
    uint32_t last = 0;

  public:
    constexpr CycleTimer() {}
    void cycleTriger();   //call this at the start of each cycle.
    void reset();         //reset the timer
    uint32_t maxTime() const { return max; }    //returns the maximum measured cycle time
    uint32_t lastTime() const { return last; }  //returns the last measured cycle time
};

/**
 * @brief Start the timer at a sertain point. 
 * Then read out the passed time since start. 
 * You can read out the passed time as manny times as needed. 
 * The timer can be restarted and stoped. 
 */
class StopWatch : private TimerMs{
  private:

  public:
    constexpr StopWatch() {}
    using TimerMs::start;     // Start the timer from idle state. (Does nothing when the timer is already running.)
    using TimerMs::restart;   // Restart the timer from 0. (Can be used from anny state.) 
    using TimerMs::stop;      // Stop the timer.
    uint32_t watch();   // Returns the passed time since the start. (Returns 0 when the stopwatch is not running.)
};

#endif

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

#include "TimLib.h"

// ********************************
// TimerMs
// ********************************

// Put the timer in ready state. (only to be used by other timer classes inheriting this class.)
void TimerMs::ready(){
  if(_state == tmrState::running){
    timeRef = elapsedTime();
    _state = tmrState::ready;
  }
}

// Go to ready state once the elapsed time reached the setpoint.
// millis() is read only once (ready() would read it a second time).
void TimerMs::readyAfter(uint32_t setpoint_ms){
  uint32_t et = elapsedTime();
  // elapsedTime() can switch the state to overflow, so check running after it.
  if(et >= setpoint_ms && _state == tmrState::running){
    timeRef = et;
    _state = tmrState::ready;
  }
}

// calculate the elapsed time and check for overflow.
uint32_t TimerMs::elapsedTime(){
  
  if(_state == tmrState::running){
    
    //time now
    uint32_t tn = millis();        

    // calculate elapsed time
    // while running timeRef holds the millis() whe the timer started.
    uint32_t et = tn - timeRef;
    
    // handle overflow
    if(et > OVERFLOW_VALUE){
      _state = tmrState::overflow;
      timeRef = OVERFLOW_VALUE;
      return OVERFLOW_VALUE;
    }

    // while running, return the elapsed time.
    return et;
  }

  // All other states return the timeRef value.
  return timeRef;
}

// stop the timer
void TimerMs::stop () { 
  _state = tmrState::idle;
  timeRef = 0;
};

// Pause the timer 
void TimerMs::pause(){
  if(_state == tmrState::running){
    // Store the already elapsed time in the timeRef prop. 
    timeRef = elapsedTime();
    // It might happen that the state has changed to overflow. 
    if(_state == tmrState::running){
      _state = tmrState::paused;
    }
  }
}

// start the timer
// has no effect on an already running timer. 
void TimerMs::start(){
  
  // Start from idle state
  if(_state == tmrState::idle){
    restart();
  }

  // Start from paused state
  else if(_state == tmrState::paused){
    // timeRef holds the already elapsed time. 
    // when running it should hold a reference for millis() to calculate the elapsed time. 
    timeRef = millis() - timeRef;
    _state = tmrState::running;
  }

  // In anny other state, do nothing.
}

// restart (or start) the timer 
void TimerMs::restart(){
  timeRef = millis (); 
  _state = tmrState::running;
}

// ********************************
// OnDelayTimer
// ********************************

bool OnDelayTimer::run(bool trigger){
  if(trigger){
    start();  //this only starts the timer when it is not already running. 
    readyAfter(delayTime_ms);  //Go to ready state once the time has passed.
  }else{
    stop(); //Stop the timer from running, go to idle state
  }
  return (state() == tmrState::ready);
}

// ********************************
// OffDelayTimer
// ********************************

bool OffDelayTimer::run(bool trigger){
  if(!trigger){
    start();  //this only starts the timer when it is not already running. 
    readyAfter(delayTime_ms);  //Go to ready state once the time has passed.
  }else{
    stop(); //Stop the timer from running, go to idle state
  }
  return trigger | (state() == tmrState::running);
}

// ********************************
// PulseTimer
// ********************************

bool PulseTimer::run(bool trigger){
  if(trigger){
    start();  //this only starts the timer when it is not already running. 
  }

  readyAfter(pulseTime_ms);  //Go to ready state once the time has passed.

  //stop the timer 
  if (!trigger & (state() == tmrState::ready)){
    stop();
  }

  return (state() == tmrState::running);
}

// ********************************
// PauseTimer
// ********************************

bool PauseTimer::run(bool trigger){
  if(trigger){
    start();  //this only starts the timer when it is not already running. 
    readyAfter(setpointTime_ms);  //Go to ready state once the time has passed.
  }else{
    pause(); //Pause the timer from running
  }
  return (state() == tmrState::ready);
}

// ********************************
// IntervalTimer
// ********************************

bool IntervalTimer::run(bool trigger){
  if(trigger){
    start();  //this only starts the timer when it is not already running. 
    if(elapsedTime() >= intervalTime_ms){
      timeRef += intervalTime_ms;
      return true;
    }
  }else{
    stop();
  }

  return false;
}

// ********************************
// LapTimer
// ********************************

uint32_t LapTimer::lap(){
  if(state() == tmrState::running){
    //normal operation
    uint32_t et = elapsedTime();
    timeRef += et;
    return et;
  }else{
    //first function call, or recovering from overflow.
    //restart() (not start()) so an overflowed timer runs again instead of returning 0 forever.
    restart();
    return 0;
  }
}

// ********************************
// CycleTimer
// ********************************

void CycleTimer::reset(){         //reset the timer
    max = 0;
    last = 0;
}

void CycleTimer::cycleTriger(){   //call this at the start of each cycle.

  // Elapsed time
  last = lap();

  //Store values
  if(last > max){ max = last; }

}

// ********************************
// StopWatch
// ********************************

uint32_t StopWatch::watch(){
  if(state() == tmrState::running){
    return elapsedTime();
  }else{
    return 0;
  }
}

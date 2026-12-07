// Countdown timer, stopwatch and pomodoro. While one runs (or is paused) the
// display shows it instead of the clock.
#ifndef TIMER_H
#define TIMER_H

#include <Arduino.h>

enum TimerMode : uint8_t { TM_TIMER = 0, TM_STOPWATCH = 1, TM_POMODORO = 2 };
enum TimerState : uint8_t { TS_IDLE = 0, TS_RUNNING = 1, TS_PAUSED = 2 };

void timerLoad();                 // settings from displayPrefs (key "timer")
void timerSaveIfChanged();        // called from saveDisplayPrefs()
void timerTick();                 // from loop(): phase changes, alarms
bool timerShowing();              // the display belongs to the timer
bool timerRunning();              // counting (not paused, not idle)
void timerDraw();                 // draw the timer face if it changed
// Web UI command: "start", "pause", "reset", "skip", "mode:N", "dur:SECONDS",
// "pomo:WORK,BREAK,LONG" (minutes)
void timerCommand(const String& cmd);
// "mode,state,ms,durSec,work,break,long,round,phase" for the web widget
// (ms = remaining for timer/pomodoro, elapsed for the stopwatch)
String timerStateText();

#endif

#pragma once
#include <windows.h>

struct Settings {
    int enabled = 1;
    int opacity = 60;            // 1-100 %
    int trailMs = 60;            // 10-150 ms
    int drawSpeed = 5;           // 0-50 cm/s, 0 = always
    int hideWhenFast = 0;
    int hideSpeed = 100;         // 20-300 cm/s
    int pauseInFullscreen = 1;
};

bool EngineInit(HANDLE hiddenFlag);   // once; hiddenFlag: event kept set while the system cursors are invisible
bool EngineStart();
void EngineStop();                    // also gives the real cursor back
bool EngineRunning();
void EngineApply(const Settings& s);  // can be called at any time
void ReloadCursors();                 // puts the user's cursor scheme back
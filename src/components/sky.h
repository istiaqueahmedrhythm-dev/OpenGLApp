#pragma once

// Resets time of day to bright midday (11:30 AM) and disables auto-cycle
void resetSkyTime();

// Advances elapsed animation time and moves timeOfDay backward (O) or forward (P)
void updateSky(float dt, bool rewindHeld, bool forwardHeld);

// Toggles slow automatic day/night progression
void toggleAutoSkyCycle();
bool isAutoSkyCycleEnabled();

// Query time & lighting state
float getTimeOfDay();
float getElapsedTime();
float getNightFactor();
void formatTimeOfDay(char* buf, int bufSize);

// Configures glClearColor, GL_LIGHT0/1/2, and GL_EXP2 horizon fog for current time
void applySkyLightingAndFog();

// Re-submits GL_LIGHT0/1/2 positions for the active ModelView matrix (normal or mirrored)
void applySkyLightPositions();

// Renders gradient sky dome, sun, moon, stars, and drifting clouds around (centerX, centerY, centerZ)
void drawSkyDome(float centerX, float centerY, float centerZ);

#pragma once

// Runtime toggle for extra scene details: lake/bridge water, outer trees, structures ('=' key)
void toggleDetails();
bool areDetailsEnabled();
void setDetailsEnabled(bool enabled);

// Runtime toggle for traditional Bengali flower wreaths at the monument base ('0' key)
void toggleWreaths();
bool areWreathsEnabled();
void setWreathsEnabled(bool enabled);

// Core plaza perimeter hedges (always rendered)
void drawHedges();

// Traditional Bengali ceremonial flower wreaths & petals at the monument base
void drawBengaliWreaths();

// Extra environment details: trees, palms, bollards, benches, entrance pylons
void drawDetailTreesAndStructures(float nightFactor);

// Collision against hedges (always), wreaths (when enabled), and island trees/structures (when details enabled)
void resolveEnvironmentCollisions(float& x, float& z, float playerRadius);

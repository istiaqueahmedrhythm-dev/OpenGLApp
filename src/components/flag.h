#pragma once

// Pre-builds the procedural flag textures once at startup
void initFlagTextures();

// Secret flag switcher ('?' key) cycling through 17 flags
void nextSecretFlag();

// Draw Flag on a Flagpole in front of the monument with animated waving cloth
void drawflag(float poleX, float baseY, float poleZ, float alpha = 1.0f, float animTime = 0.0f);

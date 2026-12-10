#pragma once

// Resets the disembodied first-person walker to the plaza entrance spawn position
void resetPlayer();

// Advances first-person movement, collisions, jump physics, and head-bob
void updatePlayer(float dt, float moveForward, float moveRight, float cameraYawDeg,
                  bool sprinting, bool jumpPressed);

// Returns the walkable surface Y height at world coordinates (x, z)
float getGroundHeight(float x, float z);

// Camera position accessors
float getPlayerX();
float getPlayerY();
float getPlayerZ();
float getPlayerEyeY();

#include "player.h"
#include "lawns.h"
#include "environment.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kPi = 3.14159265f;
constexpr float kDegToRad = kPi / 180.0f;

constexpr float kPlayerScale = 0.34f; // ~6 ft eye scale vs 15.0-unit (150 ft) monument
constexpr float kPlayerRadius = 0.16f;
constexpr float kWalkSpeed = 2.4f;
constexpr float kSprintSpeed = 5.2f;
constexpr float kJumpVelocity = 3.6f;
constexpr float kGravity = -12.0f;

// Disembodied first-person walker state
float playerX = 2.6f;
float playerY = 0.25f;
float playerZ = 52.8f;
float playerVelY = 0.0f;
bool isGrounded = true;

// Subtle walk head-bob state
float walkPhase = 0.0f;
float moveBlend = 0.0f;
float sprintBlend = 0.0f;
float headBobY = 0.0f;

// Pushes a 2D circle (px, pz, radius) outside an axis-aligned box [minX, maxX] x [minZ, maxZ]
void pushCircleOutOfAABB(float& px, float& pz, float radius,
                         float minX, float maxX, float minZ, float maxZ) {
    float closestX = std::max(minX, std::min(px, maxX));
    float closestZ = std::max(minZ, std::min(pz, maxZ));
    float dx = px - closestX;
    float dz = pz - closestZ;
    float distSq = dx * dx + dz * dz;

    if (distSq >= radius * radius) return;

    if (distSq > 1e-6f) {
        float dist = std::sqrt(distSq);
        float push = radius - dist;
        px += (dx / dist) * push;
        pz += (dz / dist) * push;
    } else {
        float dLeft = std::fabs(px - minX);
        float dRight = std::fabs(maxX - px);
        float dNear = std::fabs(pz - minZ);
        float dFar = std::fabs(maxZ - pz);
        float minD = std::min(std::min(dLeft, dRight), std::min(dNear, dFar));

        if (minD == dLeft) px = minX - radius;
        else if (minD == dRight) px = maxX + radius;
        else if (minD == dNear) pz = minZ - radius;
        else pz = maxZ + radius;
    }
}

// Pushes a 2D circle (px, pz, radius) out of a thick line segment (ax, az) -> (bx, bz)
void pushCircleOutOfSegment(float& px, float& pz, float radius,
                            float ax, float az, float bx, float bz, float halfThickness) {
    float abx = bx - ax;
    float abz = bz - az;
    float abLenSq = abx * abx + abz * abz;
    float t = 0.0f;
    if (abLenSq > 1e-6f) {
        t = ((px - ax) * abx + (pz - az) * abz) / abLenSq;
        t = std::max(0.0f, std::min(1.0f, t));
    }

    float cx = ax + t * abx;
    float cz = az + t * abz;
    float dx = px - cx;
    float dz = pz - cz;
    float minDist = radius + halfThickness;
    float distSq = dx * dx + dz * dz;

    if (distSq >= minDist * minDist) return;

    if (distSq > 1e-6f) {
        float dist = std::sqrt(distSq);
        float push = minDist - dist;
        px += (dx / dist) * push;
        pz += (dz / dist) * push;
    } else {
        float len = std::sqrt(abLenSq);
        if (len > 1e-6f) {
            px += (-abz / len) * minDist;
            pz += (abx / len) * minDist;
        }
    }
}

void resolvePlayerCollisions(float& x, float& z) {
    bool showDetails = areDetailsEnabled();

    for (int iter = 0; iter < 3; ++iter) {
        // 1. World / lake & bridge walkable containment
        if (showDetails) {
            if (z > 62.5f && z < 92.0f) {
                if (std::fabs(x) <= 6.8f) {
                    x = std::max(-6.45f, std::min(6.45f, x)); // Bridge parapets
                } else {
                    z = (z < 77.25f) ? 62.5f : 92.0f;
                }
            } else if (z >= 92.0f) {
                x = std::max(-46.0f, std::min(46.0f, x));
                z = std::max(92.0f, std::min(126.0f, z));
                if (std::fabs(x) > 6.8f && z < 92.25f) z = 92.25f;
            } else {
                // Main plaza island containment (stay out of surrounding lake moat)
                z = std::max(-10.5f, z);
                if (z < 1.5f) {
                    x = std::max(-18.2f, std::min(18.2f, x));
                } else {
                    float ax = std::fabs(x);
                    if (ax - z > 16.9f) {
                        float signX = (x >= 0.0f) ? 1.0f : -1.0f;
                        float excess = (ax - z - 16.9f) * 0.5f;
                        x -= signX * excess;
                        z += excess;
                    }
                }

                float ax = std::fabs(x);
                float cdx = ax - 39.2f;
                float cdz = z - 29.5f;
                bool onCorner = (std::fabs(cdx + cdz) * 0.70710678f <= 5.2f) &&
                                (std::fabs(cdx - cdz) * 0.70710678f <= 5.2f);
                if (!onCorner) {
                    if (z <= 55.5f) {
                        if (ax + z > 68.2f) {
                            float signX = (x >= 0.0f) ? 1.0f : -1.0f;
                            float excess = (ax + z - 68.2f) * 0.5f;
                            x -= signX * excess;
                            z -= excess;
                        }
                    } else {
                        float t = (z - 55.5f) / 7.0f;
                        float maxHalfW = 12.2f - t * 5.75f;
                        x = std::max(-maxHalfW, std::min(maxHalfW, x));
                    }
                }
            }

            // Second reflecting pool basin on the entrance bridge (X: -4.2..4.2, Z: 71..83)
            pushCircleOutOfAABB(x, z, kPlayerRadius, -4.2f, 4.2f, 71.0f, 83.0f);
        } else {
            // Flat park ground bounds when extra water/details are toggled off
            x = std::max(-115.0f, std::min(115.0f, x));
            z = std::max(-95.0f, std::min(130.0f, z));
        }

        // 2. Central reflecting pool basin (X: -5..5, Z: 13..45)
        pushCircleOutOfAABB(x, z, kPlayerRadius, -5.0f, 5.0f, 13.0f, 45.0f);

        // 3. Flagpole pedestal at (0, 45.8)
        pushCircleOutOfAABB(x, z, kPlayerRadius, -0.22f, 0.22f, 45.58f, 46.02f);

        // 4. 7 monument wings (matching monument.cpp wing geometry)
        for (int i = 0; i < 7; ++i) {
            float norm = i / 6.0f;
            float halfspan = 2.5f + (14.5f - 2.5f) * norm;
            float wingz = 6.0f - i * 0.15f;
            float apexz = 3.8f - i * 1.65f;
            pushCircleOutOfSegment(x, z, kPlayerRadius, 0.0f, apexz, -halfspan, wingz, 0.22f);
            pushCircleOutOfSegment(x, z, kPlayerRadius, 0.0f, apexz,  halfspan, wingz, 0.22f);
        }

        // 6. Front brick triangle base on the first wing
        pushCircleOutOfSegment(x, z, kPlayerRadius, -2.5f, 4.61f, 2.5f, 4.61f, 0.15f);

        // 7. Trimmed shrubs and perimeter hedges
        resolveLawnShrubCollisions(x, z, kPlayerRadius);
        resolveEnvironmentCollisions(x, z, kPlayerRadius);
    }
}
bool isInsideBeveledPodium(float ax, float z, float t) {
    float halfW      = 17.6f - t * 2.4f;
    float backZ      = -7.3f + t * 0.6f;
    float sideFrontZ =  6.6f - t * 1.2f;
    float frontHalfW =  8.8f - t * 1.4f;
    float frontZ     = 10.6f - t * 2.8f;

    if (ax > halfW || z < backZ || z > frontZ) return false;
    if (z <= sideFrontZ) return true;

    // Beveled front-corner edge from (halfW, sideFrontZ) to (frontHalfW, frontZ)
    float frac = (z - sideFrontZ) / (frontZ - sideFrontZ);
    float maxXAtZ = halfW + (frontHalfW - halfW) * frac;
    return ax <= maxXAtZ;
}
} // namespace

float getGroundHeight(float x, float z) {
    // Base outer park grass ground (-0.45f on outer lake banks when details ON, -0.35f flat grass when OFF)
    float h = areDetailsEnabled() ? -0.45f : -0.35f;
    float ax = std::fabs(x);

    // Solid terracotta front entrance causeway & south arrival plaza (top at Y = -0.30f)
    if ((ax <= 7.0f && z >= 62.5f && z <= 92.0f) ||
        (ax <= 22.0f && z >= 92.0f && z <= 104.0f) ||
        (ax <= 6.0f && z >= 104.0f && z <= 131.0f) ||
        (ax >= 22.0f && ax <= 48.0f && z >= 94.0f && z <= 98.0f)) {
        h = std::max(h, -0.30f);
    }

    // Grand flared front entrance stairs (Z: 55.5 -> 62.5, Y: 0.25 -> -0.30)
    if (z >= 55.5f && z <= 62.5f && ax <= 12.3f) {
        float t = (z - 55.5f) / 7.0f;
        h = std::max(h, 0.25f - 0.55f * t);
    }

    // Parallel-sided rear-diagonal green lawn strips (top at Y = 0.14f)
    if (z >= 1.1f && z <= 29.5f && (ax - z) >= 8.8f && (ax - z) <= 17.2f) {
        h = std::max(h, 0.14f);
    }

    // Unified Y = 0.25f 45-degree diamond terracotta plaza
    bool onMainDiamond =
        (z >= -7.5f && z <= 9.5f && ax <= 18.3f) ||
        (z >= 9.5f && z <= 55.5f && (ax - z) <= 8.8f && (ax + z) <= 67.8f);

    // 45-degree rotated corner brick terraces centered at (±39.2, 29.5), half-size 5.3
    float cdx = ax - 39.2f;
    float cdz = z - 29.5f;
    bool onCornerTerrace =
        (std::fabs(cdx + cdz) * 0.70710678f <= 5.3f) &&
        (std::fabs(cdx - cdz) * 0.70710678f <= 5.3f);

    if (onMainDiamond || onCornerTerrace) {
        h = std::max(h, 0.25f);
    }

    // Octagonal brick memorial altar centered at (0.0f, 50.0f)
    float altarDist = std::sqrt(x * x + (z - 50.0f) * (z - 50.0f));
    if (altarDist <= 2.30f) {
        h = std::max(h, 0.32f);
    }
    if (altarDist <= 1.75f) {
        h = std::max(h, 0.405f);
    }

    // 14-tier beveled monument podium stairs (exact match to platform.cpp: 0.25 -> 1.20)
    const int kSteps = 14;
    const float stepH = (1.20f - 0.25f) / kSteps;
    for (int i = kSteps - 1; i >= 0; --i) {
        float t = static_cast<float>(i) / (kSteps - 1);
        if (isInsideBeveledPodium(ax, z, t)) {
            h = std::max(h, 0.25f + (i + 1) * stepH);
            break;
        }
    }

    return h;
}

void resetPlayer() {
    playerX = 2.6f;
    playerZ = 52.8f;
    playerY = getGroundHeight(playerX, playerZ);
    playerVelY = 0.0f;
    isGrounded = true;

    walkPhase = 0.0f;
    moveBlend = 0.0f;
    sprintBlend = 0.0f;
    headBobY = 0.0f;
}

void updatePlayer(float dt, float moveForward, float moveRight, float cameraYawDeg,
                  bool sprinting, bool jumpPressed) {
    float inputLen = std::sqrt(moveForward * moveForward + moveRight * moveRight);
    bool isMoving = inputLen > 0.01f;
    if (inputLen > 1.0f) {
        moveForward /= inputLen;
        moveRight /= inputLen;
    }

    float yawRad = cameraYawDeg * kDegToRad;
    float fwdX = std::cos(yawRad);
    float fwdZ = std::sin(yawRad);
    float rightX = -std::sin(yawRad);
    float rightZ = std::cos(yawRad);

    float moveX = fwdX * moveForward + rightX * moveRight;
    float moveZ = fwdZ * moveForward + rightZ * moveRight;

    float speed = sprinting ? kSprintSpeed : kWalkSpeed;
    if (isMoving) {
        playerX += moveX * speed * dt;
        playerZ += moveZ * speed * dt;
    }

    resolvePlayerCollisions(playerX, playerZ);

    if (jumpPressed && isGrounded) {
        playerVelY = kJumpVelocity;
        isGrounded = false;
    }

    float groundY = getGroundHeight(playerX, playerZ);
    if (isGrounded && groundY >= playerY - 0.50f && groundY <= playerY + 0.50f) {
        // Smoothly step up/down curbs and stairs
        playerY += (groundY - playerY) * std::min(1.0f, dt * 18.0f);
        playerVelY = 0.0f;
    } else {
        isGrounded = false;
        playerVelY += kGravity * dt;
        playerY += playerVelY * dt;
        if (playerY <= groundY) {
            playerY = groundY;
            playerVelY = 0.0f;
            isGrounded = true;
        }
    }

    float targetMove = (isMoving && isGrounded) ? 1.0f : 0.0f;
    float targetSprint = (isMoving && sprinting && isGrounded) ? 1.0f : 0.0f;
    moveBlend += (targetMove - moveBlend) * std::min(1.0f, dt * 10.0f);
    sprintBlend += (targetSprint - sprintBlend) * std::min(1.0f, dt * 8.0f);

    if (isMoving && isGrounded) {
        float cycleSpeed = 9.0f + sprintBlend * 4.5f;
        walkPhase += dt * cycleSpeed;
        if (walkPhase > 2.0f * kPi) {
            walkPhase = std::fmod(walkPhase, 2.0f * kPi);
        }
    }

    headBobY = isGrounded
        ? std::sin(walkPhase * 2.0f) * (0.035f + sprintBlend * 0.020f) * kPlayerScale * moveBlend
        : 0.0f;
}

float getPlayerX() { return playerX; }
float getPlayerY() { return playerY; }
float getPlayerZ() { return playerZ; }
float getPlayerEyeY() { return playerY + 1.65f * kPlayerScale + headBobY; }

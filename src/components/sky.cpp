#include "sky.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
constexpr float kPi = 3.14159265f;
constexpr float kDegToRad = kPi / 180.0f;

struct SkyKeyframe {
    float hour;
    float zenith[3];
    float horizon[3];
    float light[3];
    float ambient[3];
    float fogDensity;
};

const SkyKeyframe kKeyframes[] = {
    // hour,   zenith RGB,               horizon RGB,              light RGB,                ambient RGB,              fogDensity
    {  0.00f, {0.02f, 0.04f, 0.10f}, {0.05f, 0.08f, 0.16f}, {0.22f, 0.28f, 0.45f}, {0.14f, 0.17f, 0.25f}, 0.0044f }, // Midnight
    {  5.00f, {0.05f, 0.08f, 0.20f}, {0.18f, 0.20f, 0.34f}, {0.32f, 0.34f, 0.50f}, {0.18f, 0.20f, 0.28f}, 0.0043f }, // Pre-dawn
    {  6.25f, {0.26f, 0.40f, 0.68f}, {0.95f, 0.56f, 0.34f}, {0.96f, 0.68f, 0.46f}, {0.38f, 0.30f, 0.28f}, 0.0040f }, // Sunrise
    {  8.50f, {0.28f, 0.55f, 0.88f}, {0.68f, 0.82f, 0.94f}, {0.96f, 0.94f, 0.88f}, {0.44f, 0.45f, 0.46f}, 0.0034f }, // Morning
    { 12.50f, {0.22f, 0.52f, 0.88f}, {0.66f, 0.82f, 0.94f}, {1.00f, 0.98f, 0.94f}, {0.48f, 0.49f, 0.50f}, 0.0032f }, // Midday
    { 16.75f, {0.26f, 0.48f, 0.82f}, {0.86f, 0.72f, 0.56f}, {0.98f, 0.84f, 0.66f}, {0.44f, 0.40f, 0.36f}, 0.0036f }, // Golden hour
    { 18.25f, {0.18f, 0.26f, 0.52f}, {0.94f, 0.46f, 0.28f}, {0.94f, 0.54f, 0.34f}, {0.36f, 0.26f, 0.26f}, 0.0042f }, // Sunset
    { 19.50f, {0.06f, 0.10f, 0.24f}, {0.16f, 0.20f, 0.36f}, {0.28f, 0.34f, 0.52f}, {0.18f, 0.20f, 0.30f}, 0.0045f }, // Blue hour
    { 24.00f, {0.02f, 0.04f, 0.10f}, {0.05f, 0.08f, 0.16f}, {0.22f, 0.28f, 0.45f}, {0.14f, 0.17f, 0.25f}, 0.0044f }  // Midnight wrap
};

float timeOfDay = 11.5f;
float elapsedTime = 0.0f;
bool autoCycleTime = false;

// Evaluated current sky & light state
float curZenith[3]  = {0.22f, 0.52f, 0.88f};
float curHorizon[3] = {0.66f, 0.82f, 0.94f};
float curLight[3]   = {1.00f, 0.98f, 0.94f};
float curAmbient[3] = {0.48f, 0.49f, 0.50f};
float curFogDensity = 0.0032f;

float sunDir[3]     = {0.12f, 0.94f, 0.32f};
float moonDir[3]    = {-0.12f, -0.94f, -0.32f};
float mainLightPos[4] = {0.12f, 0.94f, 0.32f, 0.0f};
float nightFactor   = 0.0f;

struct StarDef {
    float x, y, z;
    float phase;
    float speed;
    float brightness;
};

struct CloudDef {
    float azimuthDeg;
    float elevationDeg;
    float speedDegPerSec;
    float scale;
};

float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

float smoothstep01(float edge0, float edge1, float x) {
    float t = std::max(0.0f, std::min(1.0f, (x - edge0) / (edge1 - edge0)));
    return t * t * (3.0f - 2.0f * t);
}

void evaluateSkyState() {
    const int count = sizeof(kKeyframes) / sizeof(kKeyframes[0]);
    int idx = 0;
    while (idx + 1 < count && kKeyframes[idx + 1].hour < timeOfDay) {
        ++idx;
    }

    const SkyKeyframe& k0 = kKeyframes[idx];
    const SkyKeyframe& k1 = kKeyframes[std::min(idx + 1, count - 1)];
    float span = std::max(0.0001f, k1.hour - k0.hour);
    float t = std::max(0.0f, std::min(1.0f, (timeOfDay - k0.hour) / span));
    t = t * t * (3.0f - 2.0f * t); // smooth Hermite blend across keyframes

    for (int c = 0; c < 3; ++c) {
        curZenith[c]  = lerpf(k0.zenith[c],  k1.zenith[c],  t);
        curHorizon[c] = lerpf(k0.horizon[c], k1.horizon[c], t);
        curLight[c]   = lerpf(k0.light[c],   k1.light[c],   t);
        curAmbient[c] = lerpf(k0.ambient[c], k1.ambient[c], t);
    }
    curFogDensity = lerpf(k0.fogDensity, k1.fogDensity, t);

    // Sun travels East (+X) at 6:00 -> Overhead at 12:00 -> West (-X) at 18:00
    float sunAngle = ((timeOfDay - 6.0f) / 12.0f) * kPi;
    float sx = std::cos(sunAngle);
    float sy = std::sin(sunAngle) * 0.92f;
    float sz = 0.35f;
    float sLen = std::sqrt(sx * sx + sy * sy + sz * sz);
    sunDir[0] = sx / sLen;
    sunDir[1] = sy / sLen;
    sunDir[2] = sz / sLen;

    moonDir[0] = -sunDir[0];
    moonDir[1] = -sunDir[1];
    moonDir[2] = -sunDir[2];

    // Smooth night ramp as sun dips below horizon
    nightFactor = 1.0f - smoothstep01(-0.12f, 0.16f, sunDir[1]);

    if (sunDir[1] >= 0.02f) {
        mainLightPos[0] = sunDir[0];
        mainLightPos[1] = std::max(0.14f, sunDir[1]);
        mainLightPos[2] = sunDir[2];
    } else {
        mainLightPos[0] = moonDir[0];
        mainLightPos[1] = std::max(0.16f, moonDir[1]);
        mainLightPos[2] = moonDir[2];
    }
    mainLightPos[3] = 0.0f;
}

void buildOrthonormalBasis(const float dir[3], float right[3], float up[3]) {
    float ref[3] = {0.0f, 1.0f, 0.0f};
    if (std::fabs(dir[1]) > 0.92f) {
        ref[0] = 0.0f; ref[1] = 0.0f; ref[2] = 1.0f;
    }

    // right = normalize(ref x dir)
    right[0] = ref[1] * dir[2] - ref[2] * dir[1];
    right[1] = ref[2] * dir[0] - ref[0] * dir[2];
    right[2] = ref[0] * dir[1] - ref[1] * dir[0];
    float rLen = std::sqrt(right[0] * right[0] + right[1] * right[1] + right[2] * right[2]);
    right[0] /= rLen; right[1] /= rLen; right[2] /= rLen;

    // up = dir x right
    up[0] = dir[1] * right[2] - dir[2] * right[1];
    up[1] = dir[2] * right[0] - dir[0] * right[2];
    up[2] = dir[0] * right[1] - dir[1] * right[0];
}

void drawCelestialDisc(const float dir[3], float dist, float radius,
                       float r, float g, float b, float centerAlpha, float edgeAlpha) {
    float right[3], up[3];
    buildOrthonormalBasis(dir, right, up);
    float cx = dir[0] * dist;
    float cy = dir[1] * dist;
    float cz = dir[2] * dist;

    const int segs = 24;
    glBegin(GL_TRIANGLE_FAN);
        glColor4f(r, g, b, centerAlpha);
        glVertex3f(cx, cy, cz);
        glColor4f(r, g, b, edgeAlpha);
        for (int i = 0; i <= segs; ++i) {
            float a = i * 2.0f * kPi / segs;
            float ca = std::cos(a) * radius;
            float sa = std::sin(a) * radius;
            glVertex3f(cx + right[0] * ca + up[0] * sa,
                       cy + right[1] * ca + up[1] * sa,
                       cz + right[2] * ca + up[2] * sa);
        }
    glEnd();
}

void drawStars(float starAlpha) {
    if (starAlpha <= 0.02f) return;

    static StarDef stars[120];
    static bool initialized = false;
    if (!initialized) {
        unsigned int seed = 1337u;
        auto nextRand = [&seed]() {
            seed = seed * 1664525u + 1013904223u;
            return static_cast<float>((seed >> 8) & 0xFFFF) / 65535.0f;
        };
        for (int i = 0; i < 120; ++i) {
            float az = nextRand() * 2.0f * kPi;
            float el = 0.10f + nextRand() * (kPi * 0.48f - 0.10f);
            float ce = std::cos(el);
            stars[i].x = ce * std::cos(az);
            stars[i].y = std::sin(el);
            stars[i].z = ce * std::sin(az);
            stars[i].phase = nextRand() * 2.0f * kPi;
            stars[i].speed = 1.6f + nextRand() * 2.8f;
            stars[i].brightness = 0.60f + nextRand() * 0.40f;
        }
        initialized = true;
    }

    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 120; ++i) {
        float twinkle = 0.65f + 0.35f * std::sin(elapsedTime * stars[i].speed + stars[i].phase);
        float a = starAlpha * stars[i].brightness * twinkle;
        glColor4f(0.92f, 0.95f, 1.0f, a);
        glVertex3f(stars[i].x * 134.0f, stars[i].y * 134.0f, stars[i].z * 134.0f);
    }
    glEnd();
    glPointSize(1.0f);
}

void drawClouds() {
    static const CloudDef clouds[] = {
        {  12.0f, 22.0f, 0.65f, 1.15f },
        {  52.0f, 31.0f, 0.50f, 1.35f },
        {  94.0f, 19.0f, 0.70f, 1.05f },
        { 138.0f, 38.0f, 0.45f, 1.40f },
        { 182.0f, 25.0f, 0.60f, 1.20f },
        { 225.0f, 34.0f, 0.55f, 1.28f },
        { 268.0f, 21.0f, 0.68f, 1.10f },
        { 315.0f, 42.0f, 0.42f, 1.30f }
    };

    float cloudR = std::min(1.0f, curLight[0] * 0.72f + curHorizon[0] * 0.30f);
    float cloudG = std::min(1.0f, curLight[1] * 0.72f + curHorizon[1] * 0.30f);
    float cloudB = std::min(1.0f, curLight[2] * 0.72f + curHorizon[2] * 0.30f);
    float cloudAlpha = 0.78f - nightFactor * 0.45f;

    const float dist = 114.0f;
    for (const CloudDef& c : clouds) {
        float az = (c.azimuthDeg + elapsedTime * c.speedDegPerSec) * kDegToRad;
        float el = c.elevationDeg * kDegToRad;
        float cx = dist * std::cos(el) * std::cos(az);
        float cy = dist * std::sin(el);
        float cz = dist * std::cos(el) * std::sin(az);

        glPushMatrix();
            glTranslatef(cx, cy, cz);
            glRotatef(-c.azimuthDeg - elapsedTime * c.speedDegPerSec + 90.0f, 0.0f, 1.0f, 0.0f);

            glColor4f(cloudR, cloudG, cloudB, cloudAlpha);
            glPushMatrix();
                glScalef(6.2f * c.scale, 1.8f * c.scale, 2.5f * c.scale);
                glutSolidSphere(1.0f, 8, 6);
            glPopMatrix();

            glPushMatrix();
                glTranslatef(-3.6f * c.scale, -0.3f * c.scale, 0.2f * c.scale);
                glScalef(3.8f * c.scale, 1.4f * c.scale, 2.0f * c.scale);
                glutSolidSphere(1.0f, 8, 6);
            glPopMatrix();

            glPushMatrix();
                glTranslatef(3.8f * c.scale, -0.2f * c.scale, -0.2f * c.scale);
                glScalef(4.0f * c.scale, 1.5f * c.scale, 2.1f * c.scale);
                glutSolidSphere(1.0f, 8, 6);
            glPopMatrix();
        glPopMatrix();
    }
}
} // namespace

void resetSkyTime() {
    timeOfDay = 11.5f;
    autoCycleTime = false;
    evaluateSkyState();
}

void updateSky(float dt, bool rewindHeld, bool forwardHeld) {
    elapsedTime += dt;

    float timeDelta = 0.0f;
    if (rewindHeld)  timeDelta -= 2.8f * dt;
    if (forwardHeld) timeDelta += 2.8f * dt;
    if (autoCycleTime && !rewindHeld && !forwardHeld) {
        timeDelta += 0.35f * dt;
    }

    if (timeDelta != 0.0f) {
        timeOfDay = std::fmod(timeOfDay + timeDelta, 24.0f);
        if (timeOfDay < 0.0f) timeOfDay += 24.0f;
    }

    evaluateSkyState();
}

void toggleAutoSkyCycle() {
    autoCycleTime = !autoCycleTime;
}

bool isAutoSkyCycleEnabled() {
    return autoCycleTime;
}

float getTimeOfDay() {
    return timeOfDay;
}

float getElapsedTime() {
    return elapsedTime;
}

float getNightFactor() {
    return nightFactor;
}

void formatTimeOfDay(char* buf, int bufSize) {
    int totalMinutes = static_cast<int>(std::round(timeOfDay * 60.0f)) % (24 * 60);
    if (totalMinutes < 0) totalMinutes += 24 * 60;
    int hour24 = totalMinutes / 60;
    int minute = totalMinutes % 60;
    int hour12 = hour24 % 12;
    if (hour12 == 0) hour12 = 12;
    const char* ampm = (hour24 < 12) ? "AM" : "PM";

    const char* phase = "Night";
    if (timeOfDay >= 5.2f && timeOfDay < 7.2f)       phase = "Sunrise";
    else if (timeOfDay >= 7.2f && timeOfDay < 11.0f) phase = "Morning";
    else if (timeOfDay >= 11.0f && timeOfDay < 15.5f) phase = "Midday";
    else if (timeOfDay >= 15.5f && timeOfDay < 17.5f) phase = "Golden Hour";
    else if (timeOfDay >= 17.5f && timeOfDay < 19.2f) phase = "Sunset";
    else if (timeOfDay >= 19.2f && timeOfDay < 20.5f) phase = "Dusk";

    std::snprintf(buf, bufSize, "%02d:%02d %s (%s)%s",
                  hour12, minute, ampm, phase, autoCycleTime ? " [AUTO]" : "");
}

void applySkyLightPositions() {
    glLightfv(GL_LIGHT0, GL_POSITION, mainLightPos);

    if (nightFactor > 0.01f) {
        GLfloat monumentUplightPos[] = { 0.0f, 2.8f,  9.5f, 1.0f };
        GLfloat plazaUplightPos[]    = { 0.0f, 4.2f, 34.0f, 1.0f };
        glLightfv(GL_LIGHT1, GL_POSITION, monumentUplightPos);
        glLightfv(GL_LIGHT2, GL_POSITION, plazaUplightPos);
    }
}

void applySkyLightingAndFog() {
    evaluateSkyState();

    glClearColor(curHorizon[0], curHorizon[1], curHorizon[2], 1.0f);

    GLfloat diffuse[]  = { curLight[0], curLight[1], curLight[2], 1.0f };
    GLfloat ambient[]  = { curAmbient[0], curAmbient[1], curAmbient[2], 1.0f };
    float specScale = 0.85f * (1.0f - nightFactor * 0.55f);
    GLfloat specular[] = { curLight[0] * specScale, curLight[1] * specScale, curLight[2] * specScale, 1.0f };

    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);

    // Warm golden monument & plaza uplights fade in automatically at dusk/night
    if (nightFactor > 0.01f) {
        glEnable(GL_LIGHT1);
        glEnable(GL_LIGHT2);

        GLfloat warmDiff[] = { 1.00f * nightFactor, 0.72f * nightFactor, 0.36f * nightFactor, 1.0f };
        GLfloat warmAmb[]  = { 0.08f * nightFactor, 0.05f * nightFactor, 0.02f * nightFactor, 1.0f };
        GLfloat warmSpec[] = { 0.55f * nightFactor, 0.42f * nightFactor, 0.22f * nightFactor, 1.0f };

        glLightfv(GL_LIGHT1, GL_DIFFUSE, warmDiff);
        glLightfv(GL_LIGHT1, GL_AMBIENT, warmAmb);
        glLightfv(GL_LIGHT1, GL_SPECULAR, warmSpec);
        glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 0.80f);
        glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.024f);
        glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.0009f);

        GLfloat poolDiff[] = { 0.85f * nightFactor, 0.65f * nightFactor, 0.35f * nightFactor, 1.0f };
        glLightfv(GL_LIGHT2, GL_DIFFUSE, poolDiff);
        glLightfv(GL_LIGHT2, GL_AMBIENT, warmAmb);
        glLightfv(GL_LIGHT2, GL_SPECULAR, warmSpec);
        glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 0.80f);
        glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION, 0.030f);
        glLightf(GL_LIGHT2, GL_QUADRATIC_ATTENUATION, 0.0012f);
    } else {
        glDisable(GL_LIGHT1);
        glDisable(GL_LIGHT2);
    }

    applySkyLightPositions();

    // Horizon-matched atmospheric distance fog
    GLfloat fogColor[] = { curHorizon[0], curHorizon[1], curHorizon[2], 1.0f };
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_EXP2);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogf(GL_FOG_DENSITY, curFogDensity);
    glHint(GL_FOG_HINT, GL_NICEST);
}

void drawSkyDome(float centerX, float centerY, float centerZ) {
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_POINT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);

    glPushMatrix();
        glTranslatef(centerX, centerY, centerZ);

        // 1. Sky dome gradient hemisphere (-18 deg to +90 deg)
        const float domeRadius = 140.0f;
        const int stacks = 14;
        const int slices = 32;
        const float minLat = -18.0f * kDegToRad;
        const float maxLat =  90.0f * kDegToRad;

        // Warm horizon glow factor near sunrise/sunset
        float sunGlowStrength = std::max(0.0f, 1.0f - std::fabs(sunDir[1]) * 3.2f) * (1.0f - nightFactor * 0.6f);

        for (int s = 0; s < stacks; ++s) {
            float lat0 = lerpf(minLat, maxLat, static_cast<float>(s) / stacks);
            float lat1 = lerpf(minLat, maxLat, static_cast<float>(s + 1) / stacks);

            float t0 = std::max(0.0f, std::sin(lat0));
            float t1 = std::max(0.0f, std::sin(lat1));
            float blend0 = std::pow(t0, 0.65f);
            float blend1 = std::pow(t1, 0.65f);

            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= slices; ++j) {
                float lon = (static_cast<float>(j) / slices) * 2.0f * kPi;
                float cl = std::cos(lon);
                float sl = std::sin(lon);

                auto emitVertex = [&](float lat, float blend) {
                    float nx = std::cos(lat) * cl;
                    float ny = std::sin(lat);
                    float nz = std::cos(lat) * sl;

                    float r = lerpf(curHorizon[0], curZenith[0], blend);
                    float g = lerpf(curHorizon[1], curZenith[1], blend);
                    float b = lerpf(curHorizon[2], curZenith[2], blend);

                    if (sunGlowStrength > 0.01f) {
                        float dotSun = std::max(0.0f, nx * sunDir[0] + ny * sunDir[1] + nz * sunDir[2]);
                        float halo = std::pow(dotSun, 5.0f) * sunGlowStrength;
                        r = std::min(1.0f, r + 0.42f * halo);
                        g = std::min(1.0f, g + 0.22f * halo);
                        b = std::min(1.0f, b + 0.05f * halo);
                    }

                    glColor3f(r, g, b);
                    glVertex3f(nx * domeRadius, ny * domeRadius, nz * domeRadius);
                };

                emitVertex(lat0, blend0);
                emitVertex(lat1, blend1);
            }
            glEnd();
        }

        // 2. Twinkling night stars
        drawStars(smoothstep01(0.15f, 0.90f, nightFactor));

        // 3. Sun disc + soft outer glow halo
        if (sunDir[1] > -0.10f) {
            float sunVis = smoothstep01(-0.10f, 0.06f, sunDir[1]);
            drawCelestialDisc(sunDir, 132.0f, 12.5f,
                              curLight[0], curLight[1] * 0.85f, curLight[2] * 0.65f,
                              0.32f * sunVis, 0.0f);
            drawCelestialDisc(sunDir, 131.5f, 4.2f,
                              1.0f, 0.96f, 0.84f,
                              0.95f * sunVis, 0.75f * sunVis);
        }

        // 4. Pale silver-white moon disc + subtle halo
        if (moonDir[1] > -0.06f) {
            float moonVis = smoothstep01(-0.06f, 0.08f, moonDir[1]);
            drawCelestialDisc(moonDir, 132.0f, 7.5f,
                              0.70f, 0.78f, 0.96f,
                              0.22f * moonVis, 0.0f);
            drawCelestialDisc(moonDir, 131.5f, 3.1f,
                              0.94f, 0.96f, 1.00f,
                              0.92f * moonVis, 0.82f * moonVis);
        }

        // 5. Drifting clouds
        drawClouds();

    glPopMatrix();
    glPopAttrib();
}

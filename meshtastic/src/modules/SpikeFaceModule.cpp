#include "SpikeFaceModule.h"
#include "configuration.h"
#include "graphics/Screen.h"
#include "mesh/NodeDB.h"
#include "mesh/RadioInterface.h"
#include "UptimeClock.h"
#include "mesh/Throttle.h"

#if !MESHTASTIC_EXCLUDE_SPIKE_FACE

static inline int randRange(int min, int max) {
    return min + (rand() % (max - min + 1));
}

SpikeFaceModule *spikeFaceModule = nullptr;

SpikeFaceModule::SpikeFaceModule()
    : SinglePortModule("SpikeFace", meshtastic_PortNum_TEXT_MESSAGE_APP)
{
    currentMood = MOOD_DEFAULT;
    moodStartTime = 0;
    moodDuration = 0;
    isBlinking = false;
    lastBlinkTime = 0;
    gazeX = 0;
    gazeY = 0;
    nextBlinkAt = 0;
    nextWanderAt = 0;
    faceScale = 1.0f;
    faceParamGazeX = 0;
    faceParamGazeY = 0;
    scheduleNextBlink();
    scheduleNextWander();
}

void SpikeFaceModule::scheduleNextBlink() {
    nextBlinkAt = Time::getMillis() + randRange(2500, 5000);
}

void SpikeFaceModule::scheduleNextWander() {
    nextWanderAt = Time::getMillis() + randRange(3000, 5000);
}

void SpikeFaceModule::updateIdleAnimation() {
    uint32_t now = Time::getMillis();

    if (!isBlinking && Throttle::deadlinePassed(nextBlinkAt)) {
        isBlinking = true;
        lastBlinkTime = now;
    }
    if (isBlinking && (now - lastBlinkTime) >= 180) {
        isBlinking = false;
        scheduleNextBlink();
    }

    if (Throttle::deadlinePassed(nextWanderAt)) {
        gazeX = randRange(-6, 6);
        gazeY = randRange(-6, 6);
        scheduleNextWander();
    }

    if (moodDuration && Throttle::deadlinePassed(moodStartTime + moodDuration)) {
        currentMood = MOOD_DEFAULT;
        moodDuration = 0;
    }
}

int SpikeFaceModule::sc(int v) {
    return (int)(v * faceScale);
}

void SpikeFaceModule::drawMouth(OLEDDisplay *display, int cx, int y) {
    display->setColor(WHITE);
    switch (currentMood) {
        case MOOD_HAPPY:
            display->drawRect(cx - sc(10), y - sc(2), sc(21), sc(9));
            display->setColor(BLACK);
            display->drawHorizontalLine(cx - sc(8), y - sc(1), sc(17));
            display->setColor(WHITE);
            break;
        case MOOD_CURIOUS:
            display->drawCircle(cx, y + sc(1), sc(4));
            display->setColor(BLACK);
            display->drawCircle(cx, y + sc(1), sc(2));
            display->setColor(WHITE);
            break;
        case MOOD_ANGRY:
            display->drawLine(cx - sc(9), y + sc(2), cx - sc(4), y - sc(1));
            display->drawLine(cx - sc(4), y - sc(1), cx, y + sc(2));
            display->drawLine(cx, y + sc(2), cx + sc(5), y - sc(1));
            display->drawLine(cx + sc(5), y - sc(1), cx + sc(9), y + sc(2));
            break;
        case MOOD_SLEEPY:
            display->drawHorizontalLine(cx - sc(5), y + sc(1), sc(11));
            break;
        case MOOD_ASLEEP:
            display->drawHorizontalLine(cx - sc(6), y, sc(13));
            break;
        case MOOD_SCARED:
            display->drawCircle(cx, y + sc(2), sc(5));
            display->setColor(BLACK);
            display->drawCircle(cx, y + sc(2), sc(3));
            display->setColor(WHITE);
            break;
        case MOOD_FOCUSED:
            display->drawHorizontalLine(cx - sc(6), y + sc(1), sc(13));
            break;
        case MOOD_PARTY:
            display->drawRect(cx - sc(12), y - sc(2), sc(25), sc(11));
            display->setColor(BLACK);
            display->drawHorizontalLine(cx - sc(10), y - sc(1), sc(21));
            display->setColor(WHITE);
            break;
        case MOOD_GAMER:
            display->drawHorizontalLine(cx - sc(4), y + sc(1), sc(9));
            break;
        case MOOD_SILENT:
            display->drawHorizontalLine(cx - sc(6), y + sc(1), sc(13));
            break;
        case MOOD_YAWN:
            display->drawCircle(cx, y + sc(2), sc(6));
            display->setColor(BLACK);
            display->drawCircle(cx, y + sc(2), sc(4));
            display->setColor(WHITE);
            break;
        case MOOD_STAR_EYES:
            display->drawRect(cx - sc(7), y - sc(1), sc(15), sc(8));
            display->setColor(BLACK);
            display->drawHorizontalLine(cx - sc(5), y, sc(11));
            display->setColor(WHITE);
            break;
        case MOOD_HEART_EYES:
            display->drawLine(cx - sc(8), y - sc(1), cx - sc(3), y + sc(2));
            display->drawLine(cx - sc(3), y + sc(2), cx + sc(3), y + sc(2));
            display->drawLine(cx + sc(3), y + sc(2), cx + sc(8), y - sc(1));
            break;
        case MOOD_EXAGGERATED_SCARE:
            display->drawCircle(cx, y + sc(2), sc(6));
            display->setColor(BLACK);
            display->drawCircle(cx, y + sc(2), sc(4));
            display->setColor(WHITE);
            break;
        default:
            display->drawLine(cx - sc(8), y - sc(1), cx - sc(3), y + sc(2));
            display->drawLine(cx - sc(3), y + sc(2), cx + sc(3), y + sc(2));
            display->drawLine(cx + sc(3), y + sc(2), cx + sc(8), y - sc(1));
            break;
    }
}

void SpikeFaceModule::drawEyes(OLEDDisplay *display) {
    int gx = gazeX + faceParamGazeX;
    int gy = gazeY + faceParamGazeY;
    drawEyesAt(display, 38 + gx, 27 + gy, 90 + gx, 27 + gy);
}

void SpikeFaceModule::drawEyesAt(OLEDDisplay *display, int lx, int ly, int rx, int ry) {
    if (currentMood == MOOD_ASLEEP || isBlinking) {
        display->drawHorizontalLine(lx - sc(12), ly + sc(4), sc(25));
        display->drawHorizontalLine(lx - sc(10), ly + sc(5), sc(21));
        display->drawHorizontalLine(rx - sc(12), ry + sc(4), sc(25));
        display->drawHorizontalLine(rx - sc(10), ry + sc(5), sc(21));
        return;
    }

    display->setColor(WHITE);
    switch (currentMood) {
        case MOOD_HAPPY:
            display->drawRect(lx - sc(12), ly - sc(6), sc(25), sc(20));
            display->drawRect(rx - sc(12), ry - sc(6), sc(25), sc(20));
            break;
        case MOOD_CURIOUS:
            display->drawCircle(lx, ly + sc(2), sc(7));
            display->drawCircle(rx, ry + sc(2), sc(7));
            break;
        case MOOD_ANGRY:
            display->drawTriangle(lx - sc(8), ly + sc(2), lx + sc(8), ly + sc(2), lx, ly - sc(10));
            display->drawTriangle(rx - sc(8), ry + sc(2), rx + sc(8), ry + sc(2), rx, ry - sc(10));
            break;
        case MOOD_SLEEPY:
            display->drawHorizontalLine(lx - sc(10), ly + sc(2), sc(21));
            display->drawHorizontalLine(rx - sc(10), ry + sc(2), sc(21));
            break;
        case MOOD_SCARED:
            display->drawCircle(lx, ly, sc(9));
            display->setColor(BLACK);
            display->drawCircle(lx, ly, sc(6));
            display->setColor(WHITE);
            display->drawCircle(rx, ry, sc(9));
            display->setColor(BLACK);
            display->drawCircle(rx, ry, sc(6));
            display->setColor(WHITE);
            break;
        case MOOD_FOCUSED:
            display->fillCircle(lx, ly, sc(7));
            display->fillCircle(rx, ry, sc(7));
            display->setColor(BLACK);
            display->fillCircle(lx, ly, sc(2));
            display->fillCircle(rx, ry, sc(2));
            display->setColor(WHITE);
            break;
        case MOOD_PARTY:
            display->drawCircle(lx, ly - sc(2), sc(8));
            display->drawCircle(rx, ry - sc(2), sc(8));
            break;
        case MOOD_GAMER:
            display->drawRect(lx - sc(7), ly - sc(3), sc(15), sc(10));
            display->drawRect(rx - sc(7), ry - sc(3), sc(15), sc(10));
            break;
        case MOOD_SILENT:
            display->drawRect(lx - sc(8), ly - sc(4), sc(17), sc(12));
            display->drawRect(rx - sc(8), ry - sc(4), sc(17), sc(12));
            break;
        case MOOD_YAWN:
            display->drawCircle(lx, ly, sc(10));
            display->drawCircle(rx, ry, sc(10));
            break;
        case MOOD_STAR_EYES:
            for (int i = 0; i < 5; i++) {
                float angle = i * 2 * PI / 5 - PI/2;
                int x1 = lx + sc(8) * cos(angle);
                int y1 = ly + sc(8) * sin(angle);
                int x2 = lx + sc(4) * cos(angle + PI/5);
                int y2 = ly + sc(4) * sin(angle + PI/5);
                display->drawLine(lx, ly, x1, y1);
                display->drawLine(x1, y1, x2, y2);
            }
            for (int i = 0; i < 5; i++) {
                float angle = i * 2 * PI / 5 - PI/2;
                int x1 = rx + sc(8) * cos(angle);
                int y1 = ry + sc(8) * sin(angle);
                int x2 = rx + sc(4) * cos(angle + PI/5);
                int y2 = ry + sc(4) * sin(angle + PI/5);
                display->drawLine(rx, ry, x1, y1);
                display->drawLine(x1, y1, x2, y2);
            }
            break;
        case MOOD_HEART_EYES:
            display->drawCircle(lx - sc(4), ly - sc(2), sc(5));
            display->drawCircle(lx + sc(4), ly - sc(2), sc(5));
            display->drawTriangle(lx - sc(8), ly + sc(2), lx + sc(8), ly + sc(2), lx, ly + sc(8));
            display->drawCircle(rx - sc(4), ry - sc(2), sc(5));
            display->drawCircle(rx + sc(4), ry - sc(2), sc(5));
            display->drawTriangle(rx - sc(8), ry + sc(2), rx + sc(8), ry + sc(2), rx, ry + sc(8));
            break;
        case MOOD_EXAGGERATED_SCARE:
            display->drawCircle(lx, ly, sc(11));
            display->setColor(BLACK);
            display->drawCircle(lx, ly, sc(8));
            display->setColor(WHITE);
            display->drawCircle(rx, ry, sc(11));
            display->setColor(BLACK);
            display->drawCircle(rx, ry, sc(8));
            display->setColor(WHITE);
            break;
        default:
            display->fillCircle(lx, ly, sc(8));
            display->fillCircle(rx, ry, sc(8));
            display->setColor(BLACK);
            display->fillCircle(lx, ly, sc(3));
            display->fillCircle(rx, ry, sc(3));
            display->setColor(WHITE);
            break;
    }
}

void SpikeFaceModule::drawFrame(OLEDDisplay *display, OLEDDisplayUiState *state, int16_t x, int16_t y) {
    (void)state;
    (void)x;
    (void)y;

    updateIdleAnimation();

    display->clear();
    display->setColor(WHITE);

    drawEyes(display);
    drawMouth(display, 64, 49);

    display->setFont(ArialMT_Plain_10);
    display->setTextAlignment(TEXT_ALIGN_LEFT);
    display->drawString(1, 1, "SPIKE");
}

ProcessMessage SpikeFaceModule::handleReceived(const meshtastic_MeshPacket &mp) {
    LOG_INFO("SpikeFace: handleReceived portnum=%d, payload_size=%d", mp.decoded.portnum, mp.decoded.payload.size);
    if (mp.decoded.payload.size > 0 && mp.decoded.payload.bytes[0] == '!') {
        char *text = (char*)mp.decoded.payload.bytes;
        text[mp.decoded.payload.size] = '\0';
        LOG_INFO("SpikeFace: command received: %s", text);
        if (strcmp(text, "!happy") == 0) setMood(MOOD_HAPPY, 5000);
        else if (strcmp(text, "!sad") == 0) setMood(MOOD_SLEEPY, 5000);
        else if (strcmp(text, "!angry") == 0) setMood(MOOD_ANGRY, 5000);
        else if (strcmp(text, "!love") == 0) setMood(MOOD_HEART_EYES, 5000);
        else if (strcmp(text, "!star") == 0) setMood(MOOD_STAR_EYES, 5000);
        else if (strcmp(text, "!party") == 0) setMood(MOOD_PARTY, 5000);
        else if (strcmp(text, "!sleep") == 0) setMood(MOOD_ASLEEP, 10000);
        else if (strcmp(text, "!default") == 0) setMood(MOOD_DEFAULT, 0);
    }
    return ProcessMessage::CONTINUE;
}

void SpikeFaceModule::setMood(int mood, unsigned long durationMs) {
    currentMood = mood;
    moodStartTime = Time::getMillis();
    moodDuration = durationMs;
}

// Static: draw the Spike face on the Home/Standby screen
// cx = center X, cy = center Y of the face, faceScalePercent = 100 = default size
void SpikeFaceModule::drawSpikeFace(OLEDDisplay *display, int cx, int cy, int faceScalePercent)
{
    if (spikeFaceModule)
        spikeFaceModule->updateIdleAnimation();

    // Save previous scale and temporarily set it
    float prevScale = 1.0f;
    if (spikeFaceModule) {
        prevScale = spikeFaceModule->faceScale;
        spikeFaceModule->faceScale = faceScalePercent / 100.0f;
    }

    // Layout: eyes above, mouth below. Offsets scale with faceScalePercent.
    int eyeSpacing = 52 * faceScalePercent / 100; // was 38/90 -> center at 64
    int eyeOffsetY = -12 * faceScalePercent / 100;
    int mouthOffsetY = 18 * faceScalePercent / 100;

    // Keep the eyes clear of the top band: worst-case shape reaches ~sc(8) above the eye center.
    int minEyeY = 16 + 8 * faceScalePercent / 100;
    int ly = cy + eyeOffsetY;
    int ry = cy + eyeOffsetY;
    if (ly < minEyeY)
        ly = minEyeY;
    if (ry < minEyeY)
        ry = minEyeY;

    if (spikeFaceModule) {
        spikeFaceModule->drawEyesAt(display, cx - eyeSpacing / 2, ly, cx + eyeSpacing / 2, ry);
        spikeFaceModule->drawMouthAt(display, cx, cy + mouthOffsetY);
        spikeFaceModule->faceScale = prevScale; // restore
    }
}

void SpikeFaceModule::updateSpikeFaceIdle()
{
    if (spikeFaceModule)
        spikeFaceModule->updateIdleAnimation();
}

#endif // MESHTASTIC_EXCLUDE_SPIKE_FACE

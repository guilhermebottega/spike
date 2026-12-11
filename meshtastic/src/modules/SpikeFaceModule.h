#pragma once

#include "configuration.h"

#if !MESHTASTIC_EXCLUDE_SPIKE_FACE

#include "SinglePortModule.h"
#include <OLEDDisplay.h>
#include <OLEDDisplayUi.h>

class SpikeFaceModule : public SinglePortModule
{
  public:
    SpikeFaceModule();

    virtual bool wantUIFrame() override { return false; } // Not in carousel, drawn on Home screen
    virtual void drawFrame(OLEDDisplay *display, OLEDDisplayUiState *state, int16_t x, int16_t y) override;

    virtual ProcessMessage handleReceived(const meshtastic_MeshPacket &mp) override;

    void setMood(int mood, unsigned long durationMs = 0);

    // Draw the face on any display (called by UIRenderer for the Home screen)
    static void drawSpikeFace(OLEDDisplay *display, int cx, int cy, int faceScalePercent = 100);
    static void updateSpikeFaceIdle();

  private:
    enum FaceMood {
        MOOD_DEFAULT = 0,
        MOOD_HAPPY = 1,
        MOOD_CURIOUS = 2,
        MOOD_ANGRY = 3,
        MOOD_SLEEPY = 4,
        MOOD_ASLEEP = 5,
        MOOD_SCARED = 6,
        MOOD_FOCUSED = 7,
        MOOD_PARTY = 8,
        MOOD_GAMER = 9,
        MOOD_SILENT = 10,
        MOOD_YAWN = 11,
        MOOD_STAR_EYES = 12,
        MOOD_HEART_EYES = 13,
        MOOD_EXAGGERATED_SCARE = 14
    };

    int sc(int v);
    void drawMouth(OLEDDisplay *display, int cx, int y);
    void drawEyes(OLEDDisplay *display);
    // Positional variants for drawing the face at arbitrary locations (Home screen)
    void drawMouthAt(OLEDDisplay *display, int cx, int y) { drawMouth(display, cx, y); }
    void drawEyesAt(OLEDDisplay *display, int leftEyeX, int eyeY, int rightEyeX, int rightEyeY);

    int currentMood;
    unsigned long moodStartTime;
    unsigned long moodDuration;
    bool isBlinking;
    unsigned long lastBlinkTime;
    int gazeX;
    int gazeY;
    unsigned long nextBlinkAt;
    unsigned long nextWanderAt;
    float faceScale;
    int faceParamGazeX;
    int faceParamGazeY;

    void scheduleNextBlink();
    void scheduleNextWander();
    void updateIdleAnimation();
};

extern SpikeFaceModule *spikeFaceModule;

#endif // MESHTASTIC_EXCLUDE_SPIKE_FACE

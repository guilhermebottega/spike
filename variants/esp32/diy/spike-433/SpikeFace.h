#pragma once
#include <stdint.h>
#include <initializer_list>

namespace SpikeFace
{
inline uint32_t awakeSince;
constexpr int frameMs = 100;
constexpr int idle = 0;
constexpr int cycle = 80;

constexpr int frame(uint32_t elapsed, uint32_t timeout)
{
    return elapsed < timeout ? -1 : static_cast<int>(((elapsed - timeout) / frameMs) % cycle);
}

template <typename Panel> void draw(Panel &panel, int phase)
{
    const int t = phase % cycle;
    // Keyframes: gaze, vertical tilt and asymmetric lid height.
    struct Pose { int8_t x, y, tilt; };
    constexpr Pose poses[] = {{0, 0, 0},   {0, -1, 0}, {7, -3, 0}, {7, -2, 5}, {6, -2, 5}, {6, 0, 0},
                              {0, 1, 0},   {0, 2, 0},  {-7, 1, 0}, {-7, 0, -3}, {-5, -3, -3}, {-5, -3, 0},
                              {1, -1, 0},  {2, 1, 0},  {0, 2, 0}, {0, 1, 0}, {0, 0, 0}};
    static_assert(sizeof(poses) / sizeof(Pose) == cycle / 5 + 1);
    const Pose a = poses[t / 5], b = poses[t / 5 + 1];
    auto blend = [t](int from, int to) { return from + (to - from) * (t % 5) / 5; };
    const int dx = blend(a.x, b.x), dy = blend(a.y, b.y), tilt = blend(a.tilt, b.tilt);
    const bool closed = t == 28 || t == 63 || t == 67;
    const bool closing = t == 27 || t == 29 || t == 62 || t == 64 || t == 66 || t == 68;
    constexpr int inset[] = {8, 5, 4, 3, 2, 1, 1, 1};
    constexpr int pupilRadius[] = {9, 9, 9, 9, 8, 8, 7, 6, 5, 3};
    for (int side : {-1, 1}) {
        const int cx = 64 + side * 26 + dx;
        const int cy = 32 + dy - side * tilt / 2;
        const int half = closed ? 2 : closing ? 8 : 19 + side * tilt;
        const int pupil = cx + dx - side;
        for (int row = -half; row < half; ++row) {
            const int edge = half - (row < 0 ? -row : row + 1);
            const int width = 20 - (edge < 8 ? inset[edge] : 0);
            const int py = row - dy;
            if (closed || py < -10 || py >= 10) {
                panel.fillRect(cx - width, cy + row, 2 * width, 1);
            } else {
                const int radius = pupilRadius[py < 0 ? -py - 1 : py];
                const int left = width + pupil - cx - radius;
                const int right = width + cx - pupil - radius;
                if (left > 0)
                    panel.fillRect(cx - width, cy + row, left, 1);
                if (right > 0)
                    panel.fillRect(pupil + radius, cy + row, right, 1);
                if (py >= -6 && py < -2)
                    panel.fillRect(pupil - 5, cy + row, 4, 1);
            }
        }
    }
}
} // namespace SpikeFace

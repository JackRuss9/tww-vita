// 04.24 AIM WITH GYROSCOPE: the two sensor calls SwitchWaker's pc_gyro.cpp makes (Aurora's PAD on other systems), from the
// console's motion sensor. The Vita held upright: x to the right, y up, z out of the screen; radians a second.
#include <psp2/motion.h>
#include <cmath>

namespace {
constexpr int kAccel = 1, kGyro = 2, kRecords = 16;
bool g_sampling;
unsigned g_counter;
float g_gyro[3], g_accel[3];

// The mean of the readings since the last call: the sensor gives several for each picture.
void read()
{
    static SceMotionSensorState states[kRecords];
    if (sceMotionGetSensorState(states, kRecords) < 0)
        return;
    float gyro[3] = {}, accel[3] = {};
    int n = 0;
    unsigned newest = g_counter;
    for (int i = 0; i < kRecords; ++i) {
        const SceMotionSensorState& s = states[i];
        if (g_counter && int(s.counter - g_counter) <= 0)
            continue;
        if (n == 0 || int(s.counter - newest) > 0)
            newest = s.counter;
        gyro[0] += s.gyro.x, gyro[1] += s.gyro.y, gyro[2] += s.gyro.z;
        accel[0] += s.accelerometer.x, accel[1] += s.accelerometer.y, accel[2] += s.accelerometer.z;
        ++n;
    }
    if (!n)
        return;
    g_counter = newest;
    float speed = 0.0f;
    for (int i = 0; i < 3; ++i) {
        g_gyro[i] = gyro[i] / n;
        g_accel[i] = accel[i] / n * 9.80665f;
        speed += g_gyro[i] * g_gyro[i];
    }
    if (speed < 0.012f * 0.012f) // a console at rest does not turn the view
        g_gyro[0] = g_gyro[1] = g_gyro[2] = 0.0f;
    // The sensor's sign for gravity: nobody aims with the screen down or the console upside down.
    if (g_accel[1] + g_accel[2] < 0.0f)
        for (float& a : g_accel)
            a = -a;
}
} // namespace

extern "C" int PADSetSensorEnabled(unsigned, int, int enabled)
{
    if (enabled && !g_sampling) {
        g_sampling = true;
        g_counter = 0;
        sceMotionStartSampling();
        sceMotionMagnetometerOff();
    }
    return 1;
}

extern "C" int PADGetSensorData(unsigned, int sensor, float* data, int values)
{
    if (!g_sampling || values < 3)
        return 0;
    if (sensor == kGyro)
        read(); // the gyroscope is asked first, then the accelerometer of the same readings
    const float* from = sensor == kGyro ? g_gyro : g_accel;
    for (int i = 0; i < 3; ++i)
        data[i] = from[i];
    return sensor == kGyro || sensor == kAccel;
}

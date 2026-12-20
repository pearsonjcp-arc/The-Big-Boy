#pragma once

// Generated from the reference recordings (raw DI / 1 kHz sine vs each stage).
// Fitted model: pre HP + peak -> drive -> [optional first clipper + interstage HP/LP]
// -> asymmetric clipper (+ even term) -> DC block -> low shelf, mid peak, high shelf, low pass, air shelf -> output gain.

struct StageParams
{
    float drive, bias, limitPos, limitNeg, hardPos, hardNeg, even;
    float preHpHz, prePeakHz, prePeakDb, prePeakQ;
    float lowShelfHz, lowShelfDb, midHz, midDb, midQ, highShelfHz, highShelfDb, lowPassHz, lowPassQ;
    float outDb, airHz, airDb;
    bool  twoClip; float drive1, bias1, limit1Pos, limit1Neg, hard1, interHpHz, interLpHz;
};

// Drive knob: -1..+1 (noon = 0 = the matched sound) maps to dB of extra gain into the clipper(s),
// and makeupDb(d) = polynomial (highest power first) that keeps the level steady.
struct DriveCal { float downDb, upDb; float makeup[7]; };

static const StageParams kStages[4] =
{
    // I Clean
    { 1.79649f, -0.233264f, 0.432506f, 1.40693f, 1.96774f, 1.40713f, -0.05156f, 22.4539f, 422.335f, -1.14786f, 0.2f, 117.096f, -0.419274f, 588.259f, 0.304976f, 0.2f, 1907.96f, -0.56229f, 21000.0f, 0.9f, -1.92638f, 9000.0f, 0.0f, false, 1.0f, 0.0f, 1.0f, 1.0f, 2.0f, 20.0f, 20000.0f },
    // II Warm
    { 2.06494f, -0.165588f, 0.293191f, 0.648609f, 3.40547f, 1.44263f, -0.561543f, 19.2967f, 1002.54f, -0.92596f, 4.85047f, 30.0f, -1.04165f, 998.096f, 0.991225f, 5.0f, 2470.06f, 0.774067f, 19635.4f, 0.9f, -0.959929f, 9000.0f, 0.0f, false, 1.0f, 0.0f, 1.0f, 1.0f, 2.0f, 20.0f, 20000.0f },
    // III Crunch (two clippers)
    { 2.04372f, -0.00921346f, 0.172814f, 0.291477f, 2.56694f, 7.64702f, 0.611524f, 10.0f, 412.477f, -0.822954f, 0.2f, 30.0f, -2.56266f, 150.0f, -0.17041f, 0.497942f, 2037.88f, 0.393472f, 19031.0f, 0.4f, 2.68548f, 9000.0f, 0.0f, true, 4.29763f, -0.859311f, 0.05f, 2.23143f, 0.500102f, 10.0f, 21000.0f },
    // IV Filth
    { 5.18251f, -0.171161f, 0.0592192f, 0.276204f, 1.57313f, 5.52232f, -0.5577f, 19.7793f, 224.02f, -0.626004f, 0.2f, 30.0f, -2.00696f, 961.231f, -0.377717f, 5.0f, 7076.19f, -4.02571f, 21000.0f, 0.9f, -1.07519f, 9000.0f, 3.0f, false, 1.0f, 0.0f, 1.0f, 1.0f, 2.0f, 20.0f, 20000.0f },
};

static const DriveCal kDrive[4] =
{
    { 15.0f, 15.0f, { 0.189308f, 0.0582309f, -0.720708f, 0.338486f, 2.74964f, -12.6101f, 0.000215165f } },
    { 15.0f, 15.0f, { -0.0827793f, 0.194979f, -0.1433f, -0.338017f, 2.80287f, -10.223f, -0.00105816f } },
    { 20.0f, 12.0f, { 3.01856f, 0.516136f, -6.18905f, -1.65187f, 8.26353f, -8.86627f, 0.181811f } },
    { 26.0f, 12.0f, { 1.69761f, 1.25834f, -3.35273f, -4.45017f, 8.19315f, -6.00527f, 0.170358f } },
};

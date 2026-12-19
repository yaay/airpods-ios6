#pragma once
// Battery value 0-100, or -1 when the AirPods did not report it.
typedef struct { int left, right, kase; int leftCharging, rightCharging, caseCharging; unsigned exact; } RPBattery;

// Decode the unencrypted bytes of an Apple proximity frame (type 0x07). Same mapping as battery.py.
static inline int tenths(int nibble) { return nibble <= 10 ? nibble * 10 : -1; } // 15 = not reported

static inline RPBattery rp_decode(unsigned char status, unsigned char pods, unsigned char kase) {
    int swapped = !(status & 0x20), high = pods >> 4, low = pods & 0x0F, charging = kase >> 4;
    RPBattery b={0};
    b.left = tenths(swapped ? high : low);
    b.right = tenths(swapped ? low : high);
    b.kase = tenths(kase & 0x0F);
    b.leftCharging = !!(charging & (swapped ? 2 : 1));
    b.rightCharging = !!(charging & (swapped ? 1 : 2));
    b.caseCharging = !!(charging & 4);
    return b;
}


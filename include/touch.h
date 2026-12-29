#ifndef TOUCH_H
#define TOUCH_H

struct TouchSample {
    unsigned short x, y;
    unsigned short pressed;
    unsigned short invalid;
};

void RequestTouchSample(void);
int GetTouchSample(struct TouchSample *out);
void CalibrateTouch(struct TouchSample *out, const struct TouchSample *raw);

struct TouchCalibration {
    short x0, y0;
    short xScale, yScale;
};

int ComputeTouchCalibration(struct TouchCalibration *out,
                            unsigned short x1, unsigned short y1, unsigned short px1, unsigned short py1,
                            unsigned short x2, unsigned short y2, unsigned short px2, unsigned short py2);
void SetTouchCalibration(const struct TouchCalibration *cal);

#endif

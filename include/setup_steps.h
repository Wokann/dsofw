#ifndef SETUP_STEPS_H
#define SETUP_STEPS_H

enum { SETUP_NOTICE, SETUP_LANGUAGE, SETUP_CALIBRATION };

enum {
    STEP_LOST = 1, STEP_LANGUAGE, STEP_INTRO, STEP_NAME, STEP_THEME,
    STEP_DATE, STEP_TIME, STEP_BIRTHDAY, STEP_DONE
};

void InitSetupSteps(int mode);
void UpdateSetupSteps(void);
void StartStepAnimationBefore(int step);
void SetStepTransitionTarget(int step);

#endif

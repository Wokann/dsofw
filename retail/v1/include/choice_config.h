#ifndef CHOICE_CONFIG_H
#define CHOICE_CONFIG_H

struct ChoiceConfig {
    unsigned short cell, message, hitbox, key;
};

extern const unsigned long ChoiceMasks[2];
extern const struct ChoiceConfig ChoiceConfig[2];

#endif

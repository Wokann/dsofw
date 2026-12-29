#ifndef CHAT_NAMES_H
#define CHAT_NAMES_H

struct MessageBox;

void InitHistoryNames(void);
void BeginHistoryNames(void);
struct MessageBox *FindHistoryName(const unsigned short *name);
void EndHistoryNames(void);

#endif

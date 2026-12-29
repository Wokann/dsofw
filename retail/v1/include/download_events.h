#ifndef DOWNLOAD_EVENTS_H
#define DOWNLOAD_EVENTS_H

void ClearDownloadEvents(void);
int PushDownloadEvent(int event);
int PopDownloadEvent(void);
int PeekDownloadEvent(void);

#endif

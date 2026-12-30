#ifndef VERSION_H
#define VERSION_H

#define PSDM_NAME    "QuestDrop"
/* Test builds pass their own label and number (make -f tools/mk/ps5.mk VERSION=... BUILD_NUM=...) */
#ifndef PSDM_VERSION
#define PSDM_VERSION "2.2.6"
#endif
#ifndef PSDM_BUILD
#define PSDM_BUILD   154
#endif

/* Isolated from PS5 Download Manager (8130), Dump Forge (8095), OmniPad (8105), HearBridge (8090), BlueBird (8120) and ProsperoDrop (8135) */
#define PSDM_PORT        8145
#define PSDM_STREAM_PORT 8146

#endif /* VERSION_H */

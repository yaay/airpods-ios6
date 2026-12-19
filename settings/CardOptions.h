#pragma once
#include <CoreFoundation/CoreFoundation.h>

#define RP_PREFS CFSTR("com.retropods.card")
#define RP_SHOW CFSTR("ShowCard")
#define RP_SECONDS CFSTR("CardSeconds")
#define RP_BAR CFSTR("StatusIcon")     // AirPods glyph in the status bar, off unless switched on

typedef struct { int show, seconds, bar; } RPCardOptions;

static inline RPCardOptions rp_options(void) {
    // The Settings bundle and SpringBoard run as mobile. Read only on a new connection.
    CFPreferencesAppSynchronize(RP_PREFS);
    Boolean valid=0;
    Boolean show=CFPreferencesGetAppBooleanValue(RP_SHOW,RP_PREFS,&valid);
    int enabled=valid ? !!show : 1;
    CFIndex seconds=CFPreferencesGetAppIntegerValue(RP_SECONDS,RP_PREFS,&valid);
    if(!valid || (seconds!=6 && seconds!=10 && seconds!=13)) seconds=13;
    Boolean bar=CFPreferencesGetAppBooleanValue(RP_BAR,RP_PREFS,&valid);
    return (RPCardOptions){enabled,(int)seconds,valid && bar};
}

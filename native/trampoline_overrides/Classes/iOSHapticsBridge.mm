#import <UIKit/UIKit.h>
#import <Foundation/Foundation.h>
#include <string.h>

static UIImpactFeedbackGenerator *g_lightGen = nil;
static UIImpactFeedbackGenerator *g_mediumGen = nil;
static UIImpactFeedbackGenerator *g_heavyGen = nil;
static UIImpactFeedbackGenerator *g_rigidGen = nil;
static UIImpactFeedbackGenerator *g_softGen = nil;
static UINotificationFeedbackGenerator *g_notifGen = nil;
static char g_preferredLangBuf[64] = "en";

static void EnsureFallbackGenerators(void) {
    if (!g_lightGen) {
        g_lightGen = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleLight];
        [g_lightGen prepare];
    }
    if (!g_mediumGen) {
        g_mediumGen = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleMedium];
        [g_mediumGen prepare];
    }
    if (!g_heavyGen) {
        g_heavyGen = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleHeavy];
        [g_heavyGen prepare];
    }
    if (!g_rigidGen) {
        g_rigidGen = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleRigid];
        [g_rigidGen prepare];
    }
    if (!g_softGen) {
        g_softGen = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleSoft];
        [g_softGen prepare];
    }
    if (!g_notifGen) {
        g_notifGen = [[UINotificationFeedbackGenerator alloc] init];
        [g_notifGen prepare];
    }
}

extern "C" {

void iOS_TriggerImpactHaptic(int style) {
    dispatch_async(dispatch_get_main_queue(), ^{
        EnsureFallbackGenerators();
        switch (style) {
            case 0:
                if (g_lightGen) {
                    [g_lightGen impactOccurredWithIntensity:0.65];
                    [g_lightGen prepare];
                }
                break;
            case 1:
                if (g_mediumGen) {
                    [g_mediumGen impactOccurredWithIntensity:0.85];
                    [g_mediumGen prepare];
                }
                break;
            case 2:
                if (g_heavyGen) {
                    [g_heavyGen impactOccurredWithIntensity:1.0];
                    [g_heavyGen prepare];
                }
                break;
            case 3:
                if (g_rigidGen) {
                    [g_rigidGen impactOccurredWithIntensity:0.90];
                    [g_rigidGen prepare];
                }
                break;
            case 4:
                if (g_softGen) {
                    [g_softGen impactOccurredWithIntensity:0.65];
                    [g_softGen prepare];
                }
                break;
            default:
                if (g_mediumGen) {
                    [g_mediumGen impactOccurred];
                    [g_mediumGen prepare];
                }
                break;
        }
    });
}

void iOS_TriggerNotificationHaptic(int type) {
    dispatch_async(dispatch_get_main_queue(), ^{
        EnsureFallbackGenerators();
        UINotificationFeedbackType t = UINotificationFeedbackTypeSuccess;
        if (type == 1) {
            t = UINotificationFeedbackTypeWarning;
        } else if (type == 2) {
            t = UINotificationFeedbackTypeError;
        }
        if (g_notifGen) {
            [g_notifGen notificationOccurred:t];
            [g_notifGen prepare];
        }
    });
}

const char* iOS_GetPreferredLanguage(void) {
    NSArray<NSString *> *langs = [NSLocale preferredLanguages];
    NSString *first = (langs && langs.count > 0) ? langs[0] : @"en";
    const char *utf8 = [first UTF8String];
    if (!utf8 || utf8[0] == '\0') {
        utf8 = "en";
    }
    strncpy(g_preferredLangBuf, utf8, sizeof(g_preferredLangBuf) - 1);
    g_preferredLangBuf[sizeof(g_preferredLangBuf) - 1] = '\0';
    return g_preferredLangBuf;
}

}

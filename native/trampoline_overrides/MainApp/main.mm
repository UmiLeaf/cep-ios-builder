#import <Foundation/Foundation.h>
#import <UIKit/UIKit.h>
#include <UnityFramework/UnityFramework.h>
#include <cstdio>
#include <unistd.h>
#include <signal.h>
#include <execinfo.h>
#include <mach-o/ldsyms.h>

// ============================================================================
// File Paths & Crash State Management
// ============================================================================

static NSString* GetDocsPath()
{
    return [NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES) firstObject];
}

static NSString* GetCrashDumpPath()
{
    return [GetDocsPath() stringByAppendingPathComponent: @"crash_dump.txt"];
}

static NSString* GetBootLogPath()
{
    return [GetDocsPath() stringByAppendingPathComponent: @"unity_boot.log"];
}

static NSString* GetStatePath()
{
    return [GetDocsPath() stringByAppendingPathComponent: @"launch_state.plist"];
}

static int GetCrashCount()
{
    NSDictionary* dict = [NSDictionary dictionaryWithContentsOfFile: GetStatePath()];
    if (dict && [dict objectForKey: @"fail_count"])
    {
        return [[dict objectForKey: @"fail_count"] intValue];
    }
    return 0;
}

static void SetCrashCount(int count)
{
    NSDictionary* dict = @{@"fail_count": @(count), @"last_update": [NSDate date]};
    [dict writeToFile: GetStatePath() atomically: YES];
}

// ============================================================================
// Low-Level Signal & Exception Interceptors
// ============================================================================

static void WriteCrashReport(NSString* header, NSArray<NSString*>* stack)
{
    NSMutableString* report = [NSMutableString string];
    [report appendFormat: @"\n==================================================\n"];
    [report appendFormat: @"[CRASH DETECTED] %@\n", header];
    [report appendFormat: @"Time: %@\n", [NSDate date]];
    [report appendFormat: @"==================================================\n"];
    [report appendString: @"Call Stack Symbols:\n"];
    for (NSString* line in stack)
    {
        [report appendFormat: @"%@\n", line];
    }
    [report appendString: @"==================================================\n"];

    NSLog(@"%@", report);

    NSString* path = GetCrashDumpPath();
    NSFileHandle* handle = [NSFileHandle fileHandleForWritingAtPath: path];
    if (!handle)
    {
        [report writeToFile: path atomically: YES encoding: NSUTF8StringEncoding error: nil];
    }
    else
    {
        [handle seekToEndOfFile];
        [handle writeData: [report dataUsingEncoding: NSUTF8StringEncoding]];
        [handle closeFile];
    }
    fflush(stdout);
    fflush(stderr);
}

static void SignalHandler(int sig, siginfo_t* info, void* context)
{
    void* callstack[128];
    int frames = backtrace(callstack, 128);
    char** strs = backtrace_symbols(callstack, frames);

    NSMutableArray<NSString*>* stack = [NSMutableArray arrayWithCapacity: frames];
    if (strs)
    {
        for (int i = 0; i < frames; ++i)
        {
            [stack addObject: [NSString stringWithUTF8String: strs[i]]];
        }
        free(strs);
    }

    NSString* header = [NSString stringWithFormat: @"Signal %d (%s) at address %p (si_addr: %p)",
                        sig, strsignal(sig), (void*)callstack[0], info ? info->si_addr : NULL];
    WriteCrashReport(header, stack);

    _exit(sig);
}

static void UncaughtExceptionHandler(NSException* exception)
{
    NSString* header = [NSString stringWithFormat: @"NSException: %@, Reason: %@", [exception name], [exception reason]];
    WriteCrashReport(header, [exception callStackSymbols]);
}

static void InstallCrashHooks()
{
    NSSetUncaughtExceptionHandler(&UncaughtExceptionHandler);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = SignalHandler;
    sa.sa_flags = SA_SIGINFO | SA_NODEFER;

    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS,  &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);
    sigaction(SIGILL,  &sa, NULL);
    sigaction(SIGFPE,  &sa, NULL);
}

// ============================================================================
// Safe Mode View Controller & App Delegate (Pure UIKit, Zero Unity)
// ============================================================================

@interface SafeModeViewController : UIViewController
@property (nonatomic, strong) UITextView* textView;
@end

@implementation SafeModeViewController

- (void)viewDidLoad
{
    [super viewDidLoad];
    self.view.backgroundColor = [UIColor colorWithRed: 0.08 green: 0.09 blue: 0.11 alpha: 1.0];

    CGFloat topPadding = 60.0;
    CGFloat width = self.view.bounds.size.width;
    CGFloat height = self.view.bounds.size.height;

    // Header Title
    UILabel* titleLabel = [[UILabel alloc] initWithFrame: CGRectMake(20, topPadding, width - 40, 32)];
    titleLabel.text = @"CASUALTIES UNKNOWN // SAFE MODE";
    titleLabel.font = [UIFont boldSystemFontOfSize: 18];
    titleLabel.textColor = [UIColor colorWithRed: 1.0 green: 0.35 blue: 0.35 alpha: 1.0];
    titleLabel.autoresizingMask = UIViewAutoresizingFlexibleWidth;
    [self.view addSubview: titleLabel];

    // Subtitle
    UILabel* subLabel = [[UILabel alloc] initWithFrame: CGRectMake(20, topPadding + 34, width - 40, 40)];
    subLabel.text = @"Игра не смогла запуститься 3 раза подряд.\nАктивирован аварийный режим диагностики.";
    subLabel.font = [UIFont systemFontOfSize: 13];
    subLabel.textColor = [UIColor colorWithWhite: 0.7 alpha: 1.0];
    subLabel.numberOfLines = 2;
    subLabel.autoresizingMask = UIViewAutoresizingFlexibleWidth;
    [self.view addSubview: subLabel];

    // Text View for Logs
    CGFloat btnY = height - 120;
    self.textView = [[UITextView alloc] initWithFrame: CGRectMake(20, topPadding + 85, width - 40, btnY - (topPadding + 95))];
    self.textView.backgroundColor = [UIColor colorWithRed: 0.04 green: 0.05 blue: 0.06 alpha: 1.0];
    self.textView.textColor = [UIColor colorWithRed: 0.4 green: 0.9 blue: 0.6 alpha: 1.0];
    self.textView.font = [UIFont fontWithName: @"Menlo-Regular" size: 11] ?: [UIFont systemFontOfSize: 11];
    self.textView.editable = NO;
    self.textView.layer.cornerRadius = 8.0;
    self.textView.layer.borderWidth = 1.0;
    self.textView.layer.borderColor = [UIColor colorWithWhite: 0.2 alpha: 1.0].CGColor;
    self.textView.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [self.view addSubview: self.textView];

    [self loadLogsIntoView];

    // Buttons Container
    CGFloat btnWidth = (width - 60) / 3.0;

    UIButton* shareBtn = [self createButtonWithTitle: @"SHARE" frame: CGRectMake(20, btnY, btnWidth, 48) action: @selector(onShare)];
    UIButton* copyBtn = [self createButtonWithTitle: @"COPY" frame: CGRectMake(30 + btnWidth, btnY, btnWidth, 48) action: @selector(onCopy)];
    UIButton* retryBtn = [self createButtonWithTitle: @"RETRY" frame: CGRectMake(40 + btnWidth * 2, btnY, btnWidth, 48) action: @selector(onResetAndRetry)];
    retryBtn.backgroundColor = [UIColor colorWithRed: 0.15 green: 0.4 blue: 0.25 alpha: 1.0];

    [self.view addSubview: shareBtn];
    [self.view addSubview: copyBtn];
    [self.view addSubview: retryBtn];

    // Close button (top right corner)
    UIButton* closeBtn = [self createButtonWithTitle: @"CLOSE" frame: CGRectMake(width - 120, topPadding, 100, 32) action: @selector(onClose)];
    closeBtn.backgroundColor = [UIColor colorWithRed: 0.35 green: 0.15 blue: 0.15 alpha: 1.0];
    closeBtn.autoresizingMask = UIViewAutoresizingFlexibleLeftMargin;
    [self.view addSubview: closeBtn];
}

- (void)onClose
{
    if (self.presentingViewController)
    {
        [self dismissViewControllerAnimated: YES completion: nil];
    }
    else
    {
        exit(0);
    }
}

- (UIButton*)createButtonWithTitle:(NSString*)title frame:(CGRect)frame action:(SEL)action
{
    UIButton* btn = [UIButton buttonWithType: UIButtonTypeCustom];
    btn.frame = frame;
    [btn setTitle: title forState: UIControlStateNormal];
    btn.titleLabel.font = [UIFont boldSystemFontOfSize: 13];
    btn.backgroundColor = [UIColor colorWithRed: 0.15 green: 0.2 blue: 0.3 alpha: 1.0];
    btn.layer.cornerRadius = 8.0;
    btn.autoresizingMask = UIViewAutoresizingFlexibleTopMargin | UIViewAutoresizingFlexibleWidth;
    [btn addTarget: self action: action forControlEvents: UIControlEventTouchUpInside];
    return btn;
}

- (void)loadLogsIntoView
{
    NSMutableString* content = [NSMutableString string];

    NSString* crashDump = [NSString stringWithContentsOfFile: GetCrashDumpPath() encoding: NSUTF8StringEncoding error: nil];
    if (crashDump && [crashDump length] > 0)
    {
        [content appendString: @"=== CRASH DUMP ===\n"];
        [content appendString: crashDump];
        [content appendString: @"\n\n"];
    }

    NSString* bootLog = [NSString stringWithContentsOfFile: GetBootLogPath() encoding: NSUTF8StringEncoding error: nil];
    if (bootLog && [bootLog length] > 0)
    {
        [content appendString: @"=== UNITY BOOT LOG ===\n"];
        [content appendString: bootLog];
    }

    if ([content length] == 0)
    {
        [content appendString: @"Логов пока нет. Возможно, падение произошло до записи в файл."];
    }

    self.textView.text = content;
}

- (void)onShare
{
    NSMutableArray* items = [NSMutableArray array];
    if ([[NSFileManager defaultManager] fileExistsAtPath: GetCrashDumpPath()])
    {
        [items addObject: [NSURL fileURLWithPath: GetCrashDumpPath()]];
    }
    if ([[NSFileManager defaultManager] fileExistsAtPath: GetBootLogPath()])
    {
        [items addObject: [NSURL fileURLWithPath: GetBootLogPath()]];
    }
    if ([items count] == 0 && self.textView.text)
    {
        [items addObject: self.textView.text];
    }

    UIActivityViewController* act = [[UIActivityViewController alloc] initWithActivityItems: items applicationActivities: nil];
    if (act.popoverPresentationController)
    {
        act.popoverPresentationController.sourceView = self.view;
        act.popoverPresentationController.sourceRect = CGRectMake(self.view.bounds.size.width / 2.0, self.view.bounds.size.height / 2.0, 1, 1);
    }
    [self presentViewController: act animated: YES completion: nil];
}

- (void)onCopy
{
    [UIPasteboard generalPasteboard].string = self.textView.text ?: @"";
    UIAlertController* alert = [UIAlertController alertControllerWithTitle: @"Скопировано"
                                                                   message: @"Лог краша скопирован в буфер обмена."
                                                            preferredStyle: UIAlertControllerStyleAlert];
    [alert addAction: [UIAlertAction actionWithTitle: @"OK" style: UIAlertActionStyleDefault handler: nil]];
    [self presentViewController: alert animated: YES completion: nil];
}

- (void)onResetAndRetry
{
    SetCrashCount(0);
    UIAlertController* alert = [UIAlertController alertControllerWithTitle: @"Счетчик сброшен"
                                                                   message: @"Счетчик неудачных запусков обнулен. Закройте приложение и откройте заново для попытки запуска игры."
                                                            preferredStyle: UIAlertControllerStyleAlert];
    [alert addAction: [UIAlertAction actionWithTitle: @"Закрыть приложение" style: UIAlertActionStyleDestructive handler: ^(UIAlertAction* action) {
        exit(0);
    }]];
    [self presentViewController: alert animated: YES completion: nil];
}

@end

// ============================================================================
// Diagnostic Overlay Controller (Floating button during game run)
// ============================================================================

@interface DiagnosticOverlayController : NSObject
+ (instancetype)sharedInstance;
- (void)showOverlayOnWindow:(UIWindow*)window;
- (void)onDumpButtonTapped;
@end

@implementation DiagnosticOverlayController

+ (instancetype)sharedInstance
{
    static DiagnosticOverlayController* s_inst = nil;
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        s_inst = [[DiagnosticOverlayController alloc] init];
    });
    return s_inst;
}

- (void)showOverlayOnWindow:(UIWindow*)window
{
    // Completely disabled for v25: strictly no floating emoji buttons on screen.
    // Diagnostics log is available via in-game 5-tap gesture on top-right corner.
    return;
}

- (void)onDumpButtonTapped
{
    NSLog(@"[DiagnosticOverlay] Floating dump button pressed by user!");
    fflush(stdout);
    fflush(stderr);

    UIWindow* targetWindow = nil;
    if (@available(iOS 13.0, *))
    {
        for (UIWindowScene* scene in [UIApplication sharedApplication].connectedScenes)
        {
            if ([scene isKindOfClass: [UIWindowScene class]])
            {
                for (UIWindow* w in scene.windows)
                {
                    if (w.isKeyWindow)
                    {
                        targetWindow = w;
                        break;
                    }
                }
            }
            if (targetWindow) break;
        }
    }
    if (!targetWindow)
    {
        targetWindow = [UIApplication sharedApplication].keyWindow;
    }
    if (!targetWindow && [UIApplication sharedApplication].windows.count > 0)
    {
        targetWindow = [UIApplication sharedApplication].windows.firstObject;
    }

    UIViewController* rootVC = targetWindow.rootViewController;
    while (rootVC.presentedViewController)
    {
        rootVC = rootVC.presentedViewController;
    }

    if (rootVC)
    {
        SafeModeViewController* smVC = [[SafeModeViewController alloc] init];
        smVC.modalPresentationStyle = UIModalPresentationFullScreen;
        [rootVC presentViewController: smVC animated: YES completion: nil];
    }
}

@end

@interface SafeModeAppDelegate : UIResponder <UIApplicationDelegate>
@property (strong, nonatomic) UIWindow* window;
@end

@implementation SafeModeAppDelegate

- (BOOL)application:(UIApplication*)application didFinishLaunchingWithOptions:(NSDictionary*)launchOptions
{
    self.window = [[UIWindow alloc] initWithFrame: [UIScreen mainScreen].bounds];
    self.window.rootViewController = [[SafeModeViewController alloc] init];
    [self.window makeKeyAndVisible];
    return YES;
}

@end

// ============================================================================
// Main Entry Point
// ============================================================================

int main(int argc, char* argv[])
{
    @autoreleasepool
    {
        // 1. Redirect stdout and stderr immediately
        NSString* bootLogPath = GetBootLogPath();
        freopen([bootLogPath UTF8String], "a+", stdout);
        freopen([bootLogPath UTF8String], "a+", stderr);
        setvbuf(stdout, NULL, _IONBF, 0);
        setvbuf(stderr, NULL, _IONBF, 0);

        NSLog(@"==================================================");
        NSLog(@"[Casualties Unknown] Native AOT Executable Boot");
        NSLog(@"Date: %@", [NSDate date]);
        NSLog(@"==================================================");

        // 2. Install low-level crash and exception handlers
        InstallCrashHooks();

        // 3. Reset crash count for v11 so legacy counts never block game launch
        SetCrashCount(0);
        int crashCount = 0;
        NSLog(@"[Boot] v11 Clean Boot. Reset fail_count to 0.");

        // Diagnostic Floating Button disabled in v25 (strictly no overlays on screen)
        /*
        void (^attachButton)(void) = ^{
            ...
        };
        */

        // Reset crash count after 5 seconds of stable execution
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(5.0 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
            NSLog(@"[Boot] Game ran stably for 5 seconds. Resetting fail_count to 0.");
            SetCrashCount(0);
        });

        // 5. Standard Unity Framework Launch
        NSLog(@"[Boot] Step 1: Getting UnityFramework instance...");
        UnityFramework* ufw = [UnityFramework getInstance];
        if (!ufw)
        {
            NSLog(@"[Boot] FATAL: UnityFramework getInstance returned nil!");
            return 1;
        }

        NSLog(@"[Boot] Step 2: Setting execute Mach-O header...");
        [ufw setExecuteHeader: (const MachHeader*)&_mh_execute_header];

        NSLog(@"[Boot] Step 3: Starting UIApplicationMain via Unity (bundleIdWithData remains nil to use mainBundle)...");
        [ufw runUIApplicationMainWithArgc: argc argv: argv];

        NSLog(@"[Boot] UIApplicationMain finished gracefully.");
        return 0;
    }
}

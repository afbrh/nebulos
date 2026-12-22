// Test app for the Ship of Harkinian iOS core: starts the game on a thread and shows its view. Not part of Nebulos.
#import <UIKit/UIKit.h>

extern void nbsoh_start(const char* home, const char* rom);
extern int nbsoh_state(void);
extern float nbsoh_progress(void);
extern const char* nbsoh_text(void);
extern int nbsoh_attach_view(void* container);
extern void nbsoh_set_button(int, int);

@interface Vc : UIViewController
@property(strong) UIView* box;
@property(strong) UILabel* label;
@property(strong) CADisplayLink* link;
@property(assign) BOOL attached;
@end
@implementation Vc
- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = UIColor.blackColor;
    self.box = [[UIView alloc] init];
    self.box.backgroundColor = UIColor.darkGrayColor;
    [self.view addSubview:self.box];
    self.label = [[UILabel alloc] initWithFrame:CGRectMake(10, 40, 400, 30)];
    self.label.textColor = UIColor.whiteColor;
    [self.view addSubview:self.label];
    const char* home = getenv("NBSOH_HOME");
    const char* rom = getenv("NBSOH_ROM");
    nbsoh_start(home, rom);
    self.link = [CADisplayLink displayLinkWithTarget:self selector:@selector(tick)];
    [self.link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
}
- (void)viewDidLayoutSubviews {
    CGRect b = self.view.bounds;
    CGFloat w = b.size.width, h = w * 3 / 4;
    self.box.frame = CGRectMake(0, (b.size.height - h) / 2, w, h);
}
- (void)tick {
    int st = nbsoh_state();
    static int last = -1;
    if (st != last || st == 1) {
        last = st;
        self.label.text = [NSString stringWithFormat:@"state %d %.0f%% %s", st, nbsoh_progress() * 100, nbsoh_text()];
    }
    if (st >= 2 && !self.attached) {
        self.attached = nbsoh_attach_view((__bridge void*)self.box) == 1;
        NSLog(@"attach -> %d", self.attached);
    }
}
@end

@interface SceneDelegate : UIResponder <UIWindowSceneDelegate>
@property(strong) UIWindow* window;
@end
@implementation SceneDelegate
- (void)scene:(UIScene*)scene willConnectToSession:(UISceneSession*)session options:(UISceneConnectionOptions*)opts {
    UIWindowScene* ws = (UIWindowScene*)scene;
    self.window = [[UIWindow alloc] initWithWindowScene:ws];
    self.window.rootViewController = [[Vc alloc] init];
    [self.window makeKeyAndVisible];
}
@end

@interface AppDelegate : UIResponder <UIApplicationDelegate>
@end
@implementation AppDelegate
- (UISceneConfiguration*)application:(UIApplication*)app configurationForConnectingSceneSession:(UISceneSession*)s options:(UISceneConnectionOptions*)o {
    UISceneConfiguration* c = [[UISceneConfiguration alloc] initWithName:@"Default" sessionRole:s.role];
    c.delegateClass = SceneDelegate.class;
    return c;
}
@end

int main(int argc, char* argv[]) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass(AppDelegate.class));
    }
}

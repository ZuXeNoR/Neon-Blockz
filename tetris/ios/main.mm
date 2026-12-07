#import <UIKit/UIKit.h>
#include "../game.hpp"

namespace {
UIColor* rgb(unsigned value, CGFloat alpha = 1) {
    return [UIColor colorWithRed:((value >> 16) & 255) / 255.0
                          green:((value >> 8) & 255) / 255.0
                           blue:(value & 255) / 255.0 alpha:alpha];
}
constexpr unsigned palette[] = {0x3CEBFF, 0xFFD750, 0xB66AFF, 0x57F5A5,
                                 0xFF41AE, 0x588BFF, 0xFF9B4D};
void fill(CGRect rect, UIColor* color) {
    [color setFill];
    UIRectFill(rect);
}
void label(NSString* text, CGFloat x, CGFloat y, CGFloat size, UIColor* color) {
    [text drawAtPoint:CGPointMake(x, y) withAttributes:@{
        NSFontAttributeName: [UIFont monospacedSystemFontOfSize:size weight:UIFontWeightMedium],
        NSForegroundColorAttributeName: color
    }];
}
void block(CGFloat x, CGFloat y, CGFloat size, unsigned color, bool ghost = false) {
    CGContextRef context = UIGraphicsGetCurrentContext();
    CGRect rect = CGRectMake(x + 1.5, y + 1.5, size - 3, size - 3);
    CGContextSaveGState(context);
    if (!ghost && !UIAccessibilityIsReduceMotionEnabled())
        CGContextSetShadowWithColor(context, CGSizeZero, 5, rgb(color, 0.45).CGColor);
    fill(rect, rgb(color, ghost ? 0.08 : 0.8));
    CGContextSetStrokeColorWithColor(context, rgb(color, ghost ? 0.5 : 1).CGColor);
    CGContextStrokeRectWithWidth(context, rect, 1);
    if (!ghost) fill(CGRectMake(x + 4, y + 4, size - 8, 1.5), rgb(0xFFFFFF, 0.6));
    CGContextRestoreGState(context);
}
}

@interface GameView : UIView {
    tetris::Game game;
    CADisplayLink* displayLink;
    NSArray<UIButton*>* controls;
    UIButton* playButton;
    UIImage* logo;
    bool started, paused;
    double previousTime, gravity, grounded, repeatTime, flash;
    NSInteger repeatingAction;
    int lockResets;
}
- (void)suspend;
- (void)saveProgress;
@end

@implementation GameView
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (!self) return nil;
    self.backgroundColor = rgb(0x080A17);
    logo = [UIImage imageNamed:@"Logo"];
    repeatingAction = -1;
    NSMutableArray<UIButton*>* buttons = [NSMutableArray array];
    NSArray* titles = @[@"←", @"→", @"↶", @"↷", @"HOLD", @"DOWN", @"DROP", @"PAUSE"];
    NSArray* names = @[@"Move left", @"Move right", @"Rotate left", @"Rotate right",
                       @"Hold piece", @"Soft drop", @"Hard drop", @"Pause game"];
    for (NSInteger i = 0; i < titles.count; ++i) {
        UIButton* button = [UIButton buttonWithType:UIButtonTypeSystem];
        button.tag = i;
        [button setTitle:titles[i] forState:UIControlStateNormal];
        button.accessibilityLabel = names[i];
        button.titleLabel.font = [UIFont boldSystemFontOfSize:i < 4 ? 26 : 13];
        button.tintColor = rgb(i == 6 ? 0xFF41AE : 0x3CEBFF);
        button.backgroundColor = rgb(0x141E32);
        button.layer.cornerRadius = 10;
        button.layer.borderWidth = 1;
        button.layer.borderColor = rgb(0x304361).CGColor;
        [button addTarget:self action:@selector(controlPressed:) forControlEvents:UIControlEventTouchDown];
        [button addTarget:self action:@selector(controlReleased:) forControlEvents:
            UIControlEventTouchUpInside | UIControlEventTouchUpOutside | UIControlEventTouchCancel | UIControlEventTouchDragExit];
        [self addSubview:button];
        [buttons addObject:button];
    }
    controls = buttons;
    NSString* savedState = [[NSUserDefaults standardUserDefaults] stringForKey:@"savedGame"];
    if (savedState) {
        if (game.restore(std::string(savedState.UTF8String))) {
            started = true;
            paused = !game.over;
        } else {
            NSLog(@"Discarding invalid saved game state.");
            [[NSUserDefaults standardUserDefaults] removeObjectForKey:@"savedGame"];
        }
    }
    playButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [playButton setTitle:@"PLAY" forState:UIControlStateNormal];
    playButton.titleLabel.font = [UIFont boldSystemFontOfSize:20];
    playButton.tintColor = rgb(0x080A17);
    playButton.backgroundColor = rgb(0x3CEBFF);
    playButton.layer.cornerRadius = 12;
    [playButton addTarget:self action:@selector(play) forControlEvents:UIControlEventTouchUpInside];
    [self addSubview:playButton];
    [self updateControls];
    return self;
}

- (void)didMoveToWindow {
    [super didMoveToWindow];
    [displayLink invalidate];
    displayLink = nil;
    previousTime = 0;
    if (self.window) {
        displayLink = [CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)];
        displayLink.preferredFramesPerSecond = 60;
        [displayLink addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    }
}

- (CGRect)boardRect {
    CGFloat size = MIN((self.bounds.size.width - 120) / 10, (self.bounds.size.height - 230) / 20);
    return CGRectMake(16, 102, size * 10, size * 20);
}

- (void)layoutSubviews {
    [super layoutSubviews];
    CGFloat width = (self.bounds.size.width - 44) / 4;
    CGFloat top = self.bounds.size.height - 112;
    for (NSInteger i = 0; i < controls.count; ++i)
        controls[i].frame = CGRectMake(10 + (i % 4) * (width + 8), top + (i / 4) * 56, width, 48);
    CGRect board = [self boardRect];
    playButton.frame = CGRectMake(board.origin.x + 16, CGRectGetMidY(board) + 18, board.size.width - 32, 50);
    [self setNeedsDisplay];
}

- (void)resetTimers {
    gravity = grounded = repeatTime = 0;
    repeatingAction = -1;
    lockResets = 0;
}

- (void)updateControls {
    bool playing = started && !paused && !game.over;
    for (UIButton* button in controls) {
        button.enabled = button.tag == 7 ? started && !game.over : playing;
        if (button.tag == 4 && game.holdUsed) button.enabled = NO;
        button.alpha = button.enabled ? 1 : 0.35;
    }
    [controls[7] setTitle:paused ? @"RESUME" : @"PAUSE" forState:UIControlStateNormal];
    controls[7].accessibilityLabel = paused ? @"Resume game" : @"Pause game";
    playButton.hidden = playing;
    [playButton setTitle:paused ? @"RESUME" : game.over ? @"PLAY AGAIN" : @"PLAY" forState:UIControlStateNormal];
}

- (void)play {
    if (!started || game.over) { game.reset(); flash = 0; }
    started = true;
    paused = false;
    [self resetTimers];
    [self updateControls];
    [self saveProgress];
}

- (void)saveProgress {
    if (!started) return;
    NSString* savedState = [NSString stringWithUTF8String:game.serialize().c_str()];
    [[NSUserDefaults standardUserDefaults] setObject:savedState forKey:@"savedGame"];
}

- (void)suspend {
    if (started && !game.over) paused = true;
    repeatingAction = -1;
    previousTime = 0;
    [self saveProgress];
    [self updateControls];
    [self setNeedsDisplay];
}

- (void)afterLock {
    if (game.lastClear) flash = 0.6;
    [self resetTimers];
    [self saveProgress];
    [self updateControls];
}

- (void)performAction:(NSInteger)action {
    if (!started || paused || game.over) return;
    bool adjusted = false;
    switch (action) {
        case 0: adjusted = game.move(-1, 0); break;
        case 1: adjusted = game.move(1, 0); break;
        case 2: adjusted = game.rotate(false); break;
        case 3: adjusted = game.rotate(true); break;
        case 4:
            if (!game.holdUsed) { game.hold(); [self resetTimers]; }
            break;
        case 5:
            if (game.move(0, 1)) { ++game.score; gravity = grounded = 0; }
            break;
        case 6: game.hardDrop(); [self afterLock]; break;
    }
    if (adjusted && grounded > 0 && lockResets < 15) { grounded = 0; ++lockResets; }
    [self saveProgress];
    [self updateControls];
    [self setNeedsDisplay];
}

- (void)controlPressed:(UIButton*)button {
    if (button.tag == 7) {
        paused = !paused;
        repeatingAction = -1;
        [self saveProgress];
        [self updateControls];
        [self setNeedsDisplay];
    } else {
        [self performAction:button.tag];
        if (button.tag == 0 || button.tag == 1 || button.tag == 5) {
            repeatingAction = button.tag;
            repeatTime = -0.15;
        }
    }
}

- (void)controlReleased:(UIButton*)button {
    if (repeatingAction == button.tag) repeatingAction = -1;
}

- (void)tick:(CADisplayLink*)link {
    double dt = previousTime ? std::min(link.timestamp - previousTime, 0.05) : 0;
    previousTime = link.timestamp;
    if (!started || paused || game.over) return;
    flash = std::max(0.0, flash - dt);
    if (repeatingAction >= 0) {
        repeatTime += dt;
        if (repeatTime >= 0.055) { repeatTime = 0; [self performAction:repeatingAction]; }
    }
    gravity += dt;
    if (gravity >= game.fallInterval()) {
        if (game.move(0, 1)) {
            grounded = 0;
            [self saveProgress];
        }
        gravity = 0;
    }
    auto below = game.active;
    ++below.y;
    if (!game.fits(below)) {
        grounded += dt;
        if (grounded >= 0.45) { game.lock(); [self afterLock]; }
    } else grounded = 0;
    [self setNeedsDisplay];
}

- (void)preview:(int)kind x:(CGFloat)x y:(CGFloat)y size:(CGFloat)size {
    if (kind < 0) return;
    for (auto cell : tetris::shapes[kind]) block(x + cell.x * size, y + cell.y * size, size, palette[kind]);
}

- (void)drawPiece:(const tetris::Piece&)piece ghost:(bool)ghost {
    CGRect board = [self boardRect];
    CGFloat tile = board.size.width / 10;
    for (auto cell : piece.cells)
        if (piece.y + cell.y >= 0)
            block(board.origin.x + (piece.x + cell.x) * tile,
                  board.origin.y + (piece.y + cell.y) * tile, tile, palette[piece.kind], ghost);
}

- (void)drawRect:(CGRect)rect {
    (void)rect;
    UIColor* cyan = rgb(0x3CEBFF);
    UIColor* muted = rgb(0x8A9AB8);
    label(@"N E O N / BLOCKZ", 16, 10, 22, cyan);
    label([NSString stringWithFormat:@"SCORE %d", game.score], 16, 49, 15, UIColor.whiteColor);
    label([NSString stringWithFormat:@"LEVEL %d  /  LINES %d", game.level(), game.lines], 16, 74, 12, muted);
    CGRect board = [self boardRect];
    CGFloat tile = board.size.width / 10;
    fill(CGRectInset(board, -1, -1), rgb(0x3CEBFF, 0.5));
    fill(board, rgb(0x070C19));
    for (int y = 0; y < tetris::rows; ++y)
        for (int x = 0; x < tetris::columns; ++x) {
            CGFloat px = board.origin.x + x * tile, py = board.origin.y + y * tile;
            fill(CGRectMake(px + 1, py + 1, tile - 2, tile - 2), rgb(0x0D1424));
            if (game.board[y][x]) block(px, py, tile, palette[game.board[y][x] - 1]);
        }
    if (started && !game.over) { [self drawPiece:game.ghost() ghost:true]; [self drawPiece:game.active ghost:false]; }
    CGFloat side = CGRectGetMaxX(board) + 14;
    label(@"HOLD", side, 103, 12, muted);
    [self preview:game.held x:side y:128 size:16];
    label(@"NEXT", side, 195, 12, muted);
    for (int i = 0; i < 3; ++i) [self preview:game.next[i] x:side y:222 + i * 66 size:16];
    if (flash > 0) label(@"CLEAR!", side, 422, 13, rgb(0xFF41AE));
    if (!started || paused || game.over) {
        fill(board, rgb(0x080A17, 0.9));
        if (!started) {
            CGFloat size = MIN(156, board.size.width - 32);
            [logo drawInRect:CGRectMake(CGRectGetMidX(board) - size / 2,
                                       CGRectGetMidY(board) - size - 42, size, size)];
        }
        NSString* title = game.over ? @"GAME OVER" : paused ? @"PAUSED" : @"READY?";
        label(title, board.origin.x + 16, CGRectGetMidY(board) - 32, 22, cyan);
    }
}
@end

@interface GameController : UIViewController
@property(nonatomic, strong) GameView* gameView;
@end
@implementation GameController
- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = rgb(0x080A17);
    self.gameView = [[GameView alloc] initWithFrame:CGRectZero];
    [self.view addSubview:self.gameView];
}
- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    self.gameView.frame = self.view.safeAreaLayoutGuide.layoutFrame;
}
- (UIStatusBarStyle)preferredStatusBarStyle { return UIStatusBarStyleLightContent; }
@end

@interface SceneDelegate : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, strong) UIWindow* window;
@end
@implementation SceneDelegate
- (void)scene:(UIScene*)scene willConnectToSession:(UISceneSession*)session options:(UISceneConnectionOptions*)options {
    if (![scene isKindOfClass:UIWindowScene.class]) return;
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene*)scene];
    self.window.rootViewController = [GameController new];
    [self.window makeKeyAndVisible];
}
- (void)sceneWillResignActive:(UIScene*)scene {
    GameController* controller = (GameController*)self.window.rootViewController;
    [controller.gameView suspend];
}
@end

@interface AppDelegate : UIResponder <UIApplicationDelegate>
@end
@implementation AppDelegate
@end

int main(int argc, char* argv[]) {
    @autoreleasepool { return UIApplicationMain(argc, argv, nil, NSStringFromClass(AppDelegate.class)); }
}

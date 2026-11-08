#import <Cocoa/Cocoa.h>

#include "c_backend.h"
#include "c_colors.h"

extern int paused;

static int control_x = 500;
static int control_y = 355;
static BOOL digital_controls = YES;
static BOOL left_forward;
static BOOL left_reverse;
static BOOL right_forward;
static BOOL right_reverse;
static char event_queue[32];
static unsigned int event_read;
static unsigned int event_write;

static void queue_event(char key)
{
  unsigned int next = (event_write + 1) % sizeof(event_queue);
  if (next != event_read) {
    event_queue[event_write] = key;
    event_write = next;
  }
}

@interface CbzoneView : NSView
@property(nonatomic, strong) NSImage *frameImage;
- (void)updateFramebuffer:(const CbFramebuffer *)framebuffer;
@end

@implementation CbzoneView

- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }

- (void)updateFramebuffer:(const CbFramebuffer *)framebuffer
{
  static const uint8_t palette[MAX_COLORS][3] = {
    {  0,  0,  0}, { 85,221,255}, { 85,221,255}, { 85,221,255},
    { 85,221,255}, {255,255,255}, {136,136,136}, {221,221,221},
    {255, 51, 51}, {255, 51, 51}, {255, 51, 51}, { 51,221, 85},
    { 51,221, 85}, { 51,221, 85}, {255, 51, 51}, {221, 85,255},
    {255,255, 51}, {255,255, 51}, {255,255, 51}
  };
  static uint8_t rgba[CB_FB_HEIGHT][CB_FB_WIDTH][4];
  CGColorSpaceRef colorSpace;
  CGContextRef bitmapContext;
  CGImageRef image;
  int x, y;

  for (y = 0; y < CB_FB_HEIGHT; ++y)
    for (x = 0; x < CB_FB_WIDTH; ++x) {
      int value = framebuffer->pixels[y][x];
      int color = value ? (value - 1) % MAX_COLORS : COLOR_BG;
      rgba[y][x][0] = palette[color][0];
      rgba[y][x][1] = palette[color][1];
      rgba[y][x][2] = palette[color][2];
      rgba[y][x][3] = 255;
    }
  colorSpace = CGColorSpaceCreateDeviceRGB();
  bitmapContext = CGBitmapContextCreate(&rgba[0][0][0],
                                        CB_FB_WIDTH, CB_FB_HEIGHT,
                                        8, CB_FB_WIDTH * 4,
                                        colorSpace,
                                        kCGImageAlphaNoneSkipLast |
                                        kCGBitmapByteOrder32Big);
  image = CGBitmapContextCreateImage(bitmapContext);
  self.frameImage = [[NSImage alloc] initWithCGImage:image
      size:NSMakeSize(CB_FB_WIDTH, CB_FB_HEIGHT)];
  CGImageRelease(image);
  CGContextRelease(bitmapContext);
  CGColorSpaceRelease(colorSpace);
  [self setNeedsDisplay:YES];
}

- (void)drawRect:(NSRect)dirtyRect
{
  NSRect bounds = self.bounds;
  CGFloat scale = MIN(bounds.size.width / CB_FB_WIDTH,
                      bounds.size.height / CB_FB_HEIGHT);
  NSSize size = NSMakeSize(CB_FB_WIDTH * scale, CB_FB_HEIGHT * scale);
  NSRect destination = NSMakeRect((bounds.size.width - size.width) / 2.0,
                                  (bounds.size.height - size.height) / 2.0,
                                  size.width, size.height);
  [[NSColor blackColor] setFill];
  NSRectFill(bounds);
  [self.frameImage drawInRect:destination
                     fromRect:NSZeroRect
                    operation:NSCompositingOperationCopy
                     fraction:1.0
               respectFlipped:YES
                        hints:@{NSImageHintInterpolation:
                                  @(NSImageInterpolationNone)}];

}

- (void)keyDown:(NSEvent *)event
{
  NSString *characters = event.charactersIgnoringModifiers;
  unichar character = characters.length ? [characters characterAtIndex:0] : 0;
  switch (event.keyCode) {
    case 126: digital_controls = NO; control_y -= 22; break;
    case 125: digital_controls = NO; control_y += 22; break;
    case 124: digital_controls = NO; control_x += 22; break;
    case 123: digital_controls = NO; control_x -= 22; break;
    default:
      switch (character) {
        case 'r': case 'R':
          if (event.modifierFlags & NSEventModifierFlagCommand) {
            if (!event.isARepeat) queue_event('R');
          }
          else {
            digital_controls = YES;
            left_forward = YES;
          }
          break;
        case 'f': case 'F': digital_controls = YES; left_reverse = YES; break;
        case 'o': case 'O': digital_controls = YES; right_forward = YES; break;
        case 'k': case 'K': digital_controls = YES; right_reverse = YES; break;
        case ' ': queue_event('a'); break;
        case 'x': case 'X':
          left_forward = left_reverse = NO;
          right_forward = right_reverse = NO;
          control_x = 500; control_y = 355;
          queue_event('b'); queue_event('B'); break;
        case 'g': case 'G':
          if (!event.isARepeat) { queue_event('c'); queue_event('C'); }
          break;
        case 'p': case 'P':
          if (!event.isARepeat) paused = !paused;
          break;
        case 'q': case 'Q':
          if (!event.isARepeat) queue_event('Q');
          break;
        default: break;
      }
  }
  if (control_x < 260) control_x = 260;
  if (control_x > 740) control_x = 740;
  if (control_y < 135) control_y = 135;
  if (control_y > 575) control_y = 575;
}

- (void)keyUp:(NSEvent *)event
{
  NSString *characters = event.charactersIgnoringModifiers;
  unichar character = characters.length ? [characters characterAtIndex:0] : 0;
  switch (character) {
    case 'r': case 'R': left_forward = NO; break;
    case 'f': case 'F': left_reverse = NO; break;
    case 'o': case 'O': right_forward = NO; break;
    case 'k': case 'K': right_reverse = NO; break;
    case ' ': queue_event('A'); break;
    default: break;
  }
}

@end

@interface CbzoneWindowDelegate : NSObject <NSWindowDelegate>
@end

@implementation CbzoneWindowDelegate
- (BOOL)windowShouldClose:(NSWindow *)sender
{
  (void)sender;
  queue_event('Q');
  return NO;
}
- (void)windowDidResignKey:(NSNotification *)notification
{
  (void)notification;
  left_forward = left_reverse = NO;
  right_forward = right_reverse = NO;
  if (digital_controls) control_x = 500, control_y = 355;
}
@end

static NSWindow *gameWindow;
static CbzoneView *gameView;
static CbzoneWindowDelegate *windowDelegate;

static void pump_events(BOOL wait)
{
  NSDate *until = wait ? [NSDate dateWithTimeIntervalSinceNow:0.05]
                       : [NSDate distantPast];
  NSEvent *event;
  do {
    event = [NSApp nextEventMatchingMask:NSEventMaskAny
                               untilDate:until
                                  inMode:NSDefaultRunLoopMode
                                 dequeue:YES];
    if (event) [NSApp sendEvent:event];
    until = [NSDate distantPast];
  } while (event);
}

int cb_backend_start(void)
{
  NSRect frame = NSMakeRect(0, 0, 1000, 700);
  [NSApplication sharedApplication];
  [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
  gameView = [[CbzoneView alloc] initWithFrame:frame];
  gameWindow = [[NSWindow alloc]
    initWithContentRect:frame
              styleMask:NSWindowStyleMaskTitled |
                        NSWindowStyleMaskClosable |
                        NSWindowStyleMaskMiniaturizable |
                        NSWindowStyleMaskResizable
                backing:NSBackingStoreBuffered
                  defer:NO];
  windowDelegate = [[CbzoneWindowDelegate alloc] init];
  gameWindow.delegate = windowDelegate;
  gameWindow.title = @"CBZone";
  gameWindow.contentView = gameView;
  gameWindow.aspectRatio = NSMakeSize(CB_FB_WIDTH, CB_FB_HEIGHT);
  [gameWindow center];
  [gameWindow makeKeyAndOrderFront:nil];
  [gameWindow makeFirstResponder:gameView];
  [NSApp finishLaunching];
  [NSApp activateIgnoringOtherApps:YES];
  pump_events(NO);
  return 1;
}

CbFrameStyle cb_backend_frame_style(void) { return CB_FRAME_VECTOR; }

void cb_backend_present(const CbFramebuffer *framebuffer)
{
  @autoreleasepool {
    [gameView updateFramebuffer:framebuffer];
    [gameView displayIfNeeded];
    pump_events(NO);
  }
}

int cb_backend_poll(char *key, int *x, int *y)
{
  pump_events(NO);
  if (digital_controls) {
    int left = (left_forward ? 1 : 0) - (left_reverse ? 1 : 0);
    int right = (right_forward ? 1 : 0) - (right_reverse ? 1 : 0);
    control_x = 500 + (right - left) * 110;
    control_y = 355 - (right + left) * 110;
  }
  *x = control_x;
  *y = control_y;
  if (event_read == event_write)
    return 0;
  if (key) *key = event_queue[event_read];
  event_read = (event_read + 1) % sizeof(event_queue);
  return 1;
}

void cb_backend_set_position(int x, int y)
{
  control_x = x;
  control_y = y;
}

void cb_backend_beep(void) { NSBeep(); }

void cb_backend_wait_for_key(char wanted)
{
  for (;;) {
    char key = 0;
    pump_events(YES);
    if (cb_backend_poll(&key, &control_x, &control_y) &&
        (!wanted || key == wanted))
      return;
  }
}

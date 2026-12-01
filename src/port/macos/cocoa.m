/* cocoa.m - provide native macOS presentation, input, and audio */

/*
DESCRIPTION [[guide.ports.macos]]
AppKit presents the mono, side-by-side stereo, and red/cyan anaglyph
views. Side-by-side stereo puts the left eye on the left and the
gameplay-authoritative right eye on the right. On a single display the
stereo window starts at a logical 2000 by 700 and can be resized.
On an extended desktop it can use the first non-main display for
aspect-correct half-width side-by-side output.

Held keyboard controls drive the treads. The arrow keys switch to the
proportional virtual joystick, and Command-R redraws. AVFoundation
requests sample buffers from the audio engine.
*/

#include "cpkg.h"
#import <Cocoa/Cocoa.h>
#import <AVFoundation/AVFoundation.h>

#include "private/port/presentation.h"
#include "private/audio/engine.h"
#include "private/render/colors.h"

IMPORT int paused;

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
static BOOL audio_enabled = YES;
static AVAudioEngine *audioEngine;
static AVAudioSourceNode *audioSource;
static double audio_output_latency_ms;
#ifdef CBZONE_STEREO
static BOOL sbs_output;
#endif

/*******************************************************************************
*
* queue_event - enqueue a game key event
*/

LOCAL void queue_event
    (
    char key                   /* game key to enqueue */
    )
    {
    unsigned int next = (event_write + 1) % sizeof(event_queue);
    if (next != event_read)
        {
        event_queue[event_write] = key;
        event_write = next;
        }
    }

#ifndef CBZONE_ANAGLYPH
/*******************************************************************************
*
* image_for_framebuffer - convert the framebuffer into an AppKit image
*
* RETURNS: The image for the supplied framebuffer.
*/

LOCAL NSImage *image_for_framebuffer
    (
    const CbFramebuffer *framebuffer /* source framebuffer */
    )
    {
    static const uint8_t palette[MAX_COLORS][3] = {
            {0, 0, 0},      {85, 221, 255},  {85, 221, 255},  {85, 221, 255},
            {85, 221, 255}, {255, 255, 255}, {136, 136, 136}, {221, 221, 221},
            {255, 51, 51},  {255, 51, 51},   {255, 51, 51},   {51, 221, 85},
            {51, 221, 85},  {51, 221, 85},   {255, 51, 51},   {221, 85, 255},
            {255, 255, 51}, {255, 255, 51},  {255, 255, 51}
        };
    static uint8_t rgba[CB_FB_HEIGHT][CB_FB_WIDTH][4];
    CGColorSpaceRef colorSpace;
    CGContextRef bitmapContext;
    CGImageRef image;
    NSImage *result;
    int x, y;

    for (y = 0; y < CB_FB_HEIGHT; ++y)
        for (x = 0; x < CB_FB_WIDTH; ++x)
            {
            int value = framebuffer->pixels[y][x];
            int color = value ? (value - 1) % MAX_COLORS : COLOR_BG;
            rgba[y][x][0] = palette[color][0];
            rgba[y][x][1] = palette[color][1];
            rgba[y][x][2] = palette[color][2];
            rgba[y][x][3] = 255;
            }
    colorSpace = CGColorSpaceCreateDeviceRGB();
    bitmapContext = CGBitmapContextCreate(
                                          &rgba[0][0][0], CB_FB_WIDTH, CB_FB_HEIGHT, 8, CB_FB_WIDTH * 4,
                                          colorSpace, kCGImageAlphaNoneSkipLast | kCGBitmapByteOrder32Big);
    image = CGBitmapContextCreateImage(bitmapContext);
    result =
        [[NSImage alloc] initWithCGImage:image
         size:NSMakeSize(CB_FB_WIDTH, CB_FB_HEIGHT)];
    CGImageRelease(image);
    CGContextRelease(bitmapContext);
    CGColorSpaceRelease(colorSpace);
    return result;
    }
#endif

#ifdef CBZONE_ANAGLYPH
/*******************************************************************************
*
* anaglyph_fringe - compute the soft edge intensity of an anaglyph pixel
*
* RETURNS: The fringe intensity, or zero for a background pixel.
*/

LOCAL unsigned int anaglyph_fringe
    (
    uint8_t pixel,             /* encoded framebuffer pixel */
    int y                      /* framebuffer row */
    )
    {
    if (!pixel)
        return 0;
    return (y >= 450 || (pixel & CB_FB_ANAGLYPH_NEAR)) ? 192 : 96;
    }

/*******************************************************************************
*
* anaglyph_coverage - compute coverage at one eye's pixel
*
* RETURNS: The pixel coverage from 0 to 255.
*/

LOCAL unsigned int anaglyph_coverage
    (
    const CbFramebuffer *eye,  /* eye framebuffer */
    int x,                     /* pixel x coordinate */
    int y                      /* pixel y coordinate */
    )
    {
    unsigned int fringe = 0;
    if (eye->pixels[y][x])
        return 255;
    if (x > 0)
        fringe = MAX(fringe, anaglyph_fringe(eye->pixels[y][x - 1], y));
    if (x + 1 < CB_FB_WIDTH)
        fringe = MAX(fringe, anaglyph_fringe(eye->pixels[y][x + 1], y));
    if (y > 0)
        fringe = MAX(fringe, anaglyph_fringe(eye->pixels[y - 1][x], y - 1));
    if (y + 1 < CB_FB_HEIGHT)
        fringe = MAX(fringe, anaglyph_fringe(eye->pixels[y + 1][x], y + 1));
    return fringe;
    }

/*******************************************************************************
*
* image_for_anaglyph - combine both eye buffers into a red-cyan image
*
* RETURNS: The composite anaglyph image.
*/

LOCAL NSImage *image_for_anaglyph
    (
    const CbFramebuffer *left, /* left-eye framebuffer */
    const CbFramebuffer *right /* right-eye framebuffer */
    )
    {
    static uint8_t rgba[CB_FB_HEIGHT][CB_FB_WIDTH][4];
    CGColorSpaceRef colorSpace;
    CGContextRef bitmapContext;
    CGImageRef image;
    NSImage *result;
    int x, y;

    for (y = 0; y < CB_FB_HEIGHT; ++y)
        for (x = 0; x < CB_FB_WIDTH; ++x)
            {
            unsigned int red = anaglyph_coverage(left, x, y);
            unsigned int cyan = anaglyph_coverage(right, x, y);
            rgba[y][x][0] = red;
            rgba[y][x][1] = (cyan * 0xc0 + 127) / 255;
            rgba[y][x][2] = cyan;
            rgba[y][x][3] = 255;
            }
    colorSpace = CGColorSpaceCreateDeviceRGB();
    bitmapContext = CGBitmapContextCreate(
                                          &rgba[0][0][0], CB_FB_WIDTH, CB_FB_HEIGHT, 8, CB_FB_WIDTH * 4,
                                          colorSpace, kCGImageAlphaNoneSkipLast | kCGBitmapByteOrder32Big);
    image = CGBitmapContextCreateImage(bitmapContext);
    result =
        [[NSImage alloc] initWithCGImage:image
         size:NSMakeSize(CB_FB_WIDTH, CB_FB_HEIGHT)];
    CGImageRelease(image);
    CGContextRelease(bitmapContext);
    CGColorSpaceRelease(colorSpace);
    return result;
    }
#endif

@interface CbzoneView : NSView
#ifdef CBZONE_STEREO
#ifdef CBZONE_ANAGLYPH
@property(nonatomic, strong) NSImage *anaglyphImage;
#else
@property(nonatomic, strong) NSImage *leftEyeImage;
@property(nonatomic, strong) NSImage *rightEyeImage;
#endif
#else
@property(nonatomic, strong) NSImage *frameImage;
#endif
#ifdef CBZONE_STEREO
- (void)updateLeftFramebuffer:(const CbFramebuffer *)left
    rightFramebuffer:(const CbFramebuffer *)right;
#else
- (void)updateFramebuffer:(const CbFramebuffer *)framebuffer;
#endif
@end

@implementation CbzoneView

- (BOOL)isFlipped
    {
    return YES;
    }
- (BOOL)acceptsFirstResponder
    {
    return YES;
    }

#ifdef CBZONE_STEREO
- (void)updateLeftFramebuffer:(const CbFramebuffer *)left
    rightFramebuffer:(const CbFramebuffer *)right
#else
- (void)updateFramebuffer:(const CbFramebuffer *)framebuffer
#endif
    {
#ifdef CBZONE_STEREO
#ifdef CBZONE_ANAGLYPH
    self.anaglyphImage = image_for_anaglyph(left, right);
#else
    self.leftEyeImage = image_for_framebuffer(left);
    self.rightEyeImage = image_for_framebuffer(right);
#endif
#else
    self.frameImage = image_for_framebuffer(framebuffer);
#endif
    [self setNeedsDisplay:YES];
    }

- (void)drawRect:(NSRect)dirtyRect
    {
    NSRect bounds = self.bounds;
#ifdef CBZONE_STEREO
#ifdef CBZONE_ANAGLYPH
    CGFloat scale =
        MIN(bounds.size.width / CB_FB_WIDTH, bounds.size.height / CB_FB_HEIGHT);
    NSSize size = NSMakeSize(CB_FB_WIDTH * scale, CB_FB_HEIGHT * scale);
    NSRect destination = NSMakeRect((bounds.size.width - size.width) / 2.0,
                                    (bounds.size.height - size.height) / 2.0,
                                    size.width, size.height);
    NSImageInterpolation interpolation = NSImageInterpolationNone;
#else
    NSRect leftDestination, rightDestination;
    NSImageInterpolation interpolation;
    CGFloat scale;

    if (sbs_output)
        {
        /*
         * A half-SBS television expands each encoded half to the full panel.
         * Compute layout in decoded-eye space, then halve only the encoded width.
         * This preserves the 1000:700 game aspect ratio after TV expansion.
         */
        CGFloat halfWidth = bounds.size.width / 2.0;
        scale = MIN(bounds.size.width / CB_FB_WIDTH,
                    bounds.size.height / CB_FB_HEIGHT);
        CGFloat encodedWidth = CB_FB_WIDTH * scale / 2.0;
        CGFloat encodedHeight = CB_FB_HEIGHT * scale;
        CGFloat inset = (halfWidth - encodedWidth) / 2.0;
        CGFloat top = (bounds.size.height - encodedHeight) / 2.0;
        leftDestination = NSMakeRect(inset, top, encodedWidth, encodedHeight);
        rightDestination =
            NSMakeRect(halfWidth + inset, top, encodedWidth, encodedHeight);
        interpolation = NSImageInterpolationHigh;
        }
    else
        {
        scale = MIN(bounds.size.width / (CB_FB_WIDTH * 2),
                    bounds.size.height / CB_FB_HEIGHT);
        CGFloat eyeWidth = CB_FB_WIDTH * scale;
        CGFloat eyeHeight = CB_FB_HEIGHT * scale;
        CGFloat left = (bounds.size.width - eyeWidth * 2.0) / 2.0;
        CGFloat top = (bounds.size.height - eyeHeight) / 2.0;
        leftDestination = NSMakeRect(left, top, eyeWidth, eyeHeight);
        rightDestination =
            NSMakeRect(left + eyeWidth, top, eyeWidth, eyeHeight);
        interpolation =
            scale < 1.0 ? NSImageInterpolationHigh : NSImageInterpolationNone;
        }
#endif
#else
    CGFloat scale =
        MIN(bounds.size.width / CB_FB_WIDTH, bounds.size.height / CB_FB_HEIGHT);
    NSSize size = NSMakeSize(CB_FB_WIDTH * scale, CB_FB_HEIGHT * scale);
    NSRect destination = NSMakeRect((bounds.size.width - size.width) / 2.0,
                                    (bounds.size.height - size.height) / 2.0,
                                    size.width, size.height);
    NSImageInterpolation interpolation = NSImageInterpolationNone;
#endif
    [[NSColor blackColor] setFill];
    NSRectFill(bounds);
#ifdef CBZONE_STEREO
#ifdef CBZONE_ANAGLYPH
    [self.anaglyphImage
     drawInRect:destination
     fromRect:NSZeroRect
     operation:NSCompositingOperationCopy
     fraction:1.0
     respectFlipped:YES
     hints:@{NSImageHintInterpolation : @(interpolation)}];
#else
    [self.leftEyeImage
     drawInRect:leftDestination
     fromRect:NSZeroRect
     operation:NSCompositingOperationCopy
     fraction:1.0
     respectFlipped:YES
     hints:@{NSImageHintInterpolation : @(interpolation)}];
    [self.rightEyeImage
     drawInRect:rightDestination
     fromRect:NSZeroRect
     operation:NSCompositingOperationCopy
     fraction:1.0
     respectFlipped:YES
     hints:@{NSImageHintInterpolation : @(interpolation)}];
#endif
#else
    [self.frameImage drawInRect:destination
     fromRect:NSZeroRect
     operation:NSCompositingOperationCopy
     fraction:1.0
     respectFlipped:YES
     hints:@{NSImageHintInterpolation : @(interpolation)}];
#endif
    }

- (void)keyDown:(NSEvent *)event
    {
    NSString *characters = event.charactersIgnoringModifiers;
    unichar character = characters.length ? [characters characterAtIndex:0] : 0;
    switch (event.keyCode)
    {
    case 126:
        digital_controls = NO;
        control_y -= 22;
        break;
    case 125:
        digital_controls = NO;
        control_y += 22;
        break;
    case 124:
        digital_controls = NO;
        control_x += 22;
        break;
    case 123:
        digital_controls = NO;
        control_x -= 22;
        break;
    default:
        switch (character)
        {
        case 'r':
        case 'R':
            if (event.modifierFlags & NSEventModifierFlagCommand)
                {
                if (!event.isARepeat)
                    queue_event('R');
                }
            else
                {
                digital_controls = YES;
                left_forward = YES;
                }
            break;
        case 'f':
        case 'F':
            digital_controls = YES;
            left_reverse = YES;
            break;
        case 'o':
        case 'O':
            digital_controls = YES;
            right_forward = YES;
            break;
        case 'k':
        case 'K':
            digital_controls = YES;
            right_reverse = YES;
            break;
        case ' ':
            queue_event('a');
            break;
        case 'x':
        case 'X':
            left_forward = left_reverse = NO;
            right_forward = right_reverse = NO;
            control_x = 500;
            control_y = 355;
            queue_event('b');
            queue_event('B');
            break;
        case 'g':
        case 'G':
            if (!event.isARepeat)
                {
                queue_event('c');
                queue_event('C');
                }
            break;
        case 'p':
        case 'P':
            if (!event.isARepeat)
                paused = !paused;
            break;
        case 'q':
        case 'Q':
            if (!event.isARepeat)
                queue_event('Q');
            break;
        default:
            break;
        }
    }
    if (control_x < 260)
        control_x = 260;
    if (control_x > 740)
        control_x = 740;
    if (control_y < 135)
        control_y = 135;
    if (control_y > 575)
        control_y = 575;
    }

- (void)keyUp:(NSEvent *)event
    {
    NSString *characters = event.charactersIgnoringModifiers;
    unichar character = characters.length ? [characters characterAtIndex:0] : 0;
    switch (character)
    {
    case 'r':
    case 'R':
        left_forward = NO;
        break;
    case 'f':
    case 'F':
        left_reverse = NO;
        break;
    case 'o':
    case 'O':
        right_forward = NO;
        break;
    case 'k':
    case 'K':
        right_reverse = NO;
        break;
    case ' ':
        queue_event('A');
        break;
    default:
        break;
    }
    }

@end

/*
 * AppKit borderless windows do not become key by default. The HDMI SBS
 * presenter is borderless, but must still own keyboard controls.
 */
@interface CbzoneWindow : NSWindow
@end

@implementation CbzoneWindow
- (BOOL)canBecomeKeyWindow
    {
    return YES;
    }
- (BOOL)canBecomeMainWindow
    {
    return YES;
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
    if (digital_controls)
        control_x = 500, control_y = 355;
    }
@end

static CbzoneWindow *gameWindow;
static CbzoneView *gameView;
static CbzoneWindowDelegate *windowDelegate;

/*******************************************************************************
*
* pump_events - dispatch pending AppKit events
*/

LOCAL void pump_events
    (
    BOOL wait                  /* whether to wait for the first event */
    )
    {
    NSDate *until = wait ? [NSDate dateWithTimeIntervalSinceNow:0.05]
                         : [NSDate distantPast];
    NSEvent *event;
    do
        {
        event = [NSApp nextEventMatchingMask:NSEventMaskAny
                 untilDate:until
                 inMode:NSDefaultRunLoopMode
                 dequeue:YES];
        if (event)
            [NSApp sendEvent:event];
        until = [NSDate distantPast];
        } while (event);
    }

/*******************************************************************************
*
* start_audio - initialize and start native audio output
*/

LOCAL void start_audio
    (
    void
    )
    {
    NSError *error = nil;
    AVAudioFormat *format;

    audioEngine = [[AVAudioEngine alloc] init];
    format = [[AVAudioFormat alloc] initStandardFormatWithSampleRate:48000.0
              channels:2];
    audioSource = [[AVAudioSourceNode alloc]
                   initWithFormat:format
                   renderBlock:^OSStatus (BOOL *silence, const AudioTimeStamp *timestamp,
                                          AVAudioFrameCount frameCount,
                                          AudioBufferList *outputData) {
                       float *left = outputData->mBuffers[0].mData;
                       float *right = outputData->mBuffers[1].mData;
                       (void)silence;
                       (void)timestamp;
                       audioEngineRender(left, right, frameCount, 48000.0f);
                       return noErr;
                       }];
    [audioEngine attachNode:audioSource];
    [audioEngine connect:audioSource
     to:audioEngine.mainMixerNode
     format:format];
    if (![audioEngine startAndReturnError:&error])
        {
        fprintf(stderr, "Unable to start audio: %s\n",
                error.localizedDescription.UTF8String);
        audioEngine = nil;
        audioSource = nil;
        }
    else
        {
        audio_output_latency_ms =
            audioSource.outputPresentationLatency * 1000.0;
        fprintf(stderr, "audio: CoreAudio reported output latency %.1f ms\n",
                audio_output_latency_ms);
        }
    }

/*******************************************************************************
*
* cb_backend_start - initialize the macOS display and audio backend
*
* RETURNS: 1 after initialization.
*/

int cb_backend_start
    (
    void
    )
    {
#ifdef CBZONE_STEREO
#ifndef CBZONE_ANAGLYPH
    NSScreen *outputScreen = nil;
#endif
    NSRect frame;
    NSWindowStyleMask style;
#else
    NSRect frame = NSMakeRect(0, 0, 1000, 700);
#endif
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
#ifdef CBZONE_STEREO
#ifdef CBZONE_ANAGLYPH
    frame = NSMakeRect(0, 0, CB_FB_WIDTH, CB_FB_HEIGHT);
    style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
            NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
    sbs_output = NO;
#else
    if (NSScreen.screens.count > 1)
        {
        NSScreen *mainScreen = NSScreen.mainScreen;
        for (NSScreen *screen in NSScreen.screens)
            if (screen != mainScreen)
                {
                outputScreen = screen;
                break;
                }
        }
    sbs_output = outputScreen != nil;
    frame = sbs_output ? outputScreen.frame
                       : NSMakeRect(0, 0, CB_FB_WIDTH * 2, CB_FB_HEIGHT);
    style = sbs_output ? NSWindowStyleMaskBorderless
                       : NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
            NSWindowStyleMaskMiniaturizable |
            NSWindowStyleMaskResizable;
#endif
    gameView = [[CbzoneView alloc]
                initWithFrame:NSMakeRect(0, 0, frame.size.width, frame.size.height)];
#else
    gameView = [[CbzoneView alloc] initWithFrame:frame];
#endif
    gameWindow =
        [[CbzoneWindow alloc] initWithContentRect:frame
#ifdef CBZONE_STEREO
         styleMask:style
#else
         styleMask:
         NSWindowStyleMaskTitled |
         NSWindowStyleMaskClosable |
         NSWindowStyleMaskMiniaturizable |
         NSWindowStyleMaskResizable
#endif
         backing:NSBackingStoreBuffered
         defer:NO];
    windowDelegate = [[CbzoneWindowDelegate alloc] init];
    gameWindow.delegate = windowDelegate;
    gameWindow.title =
#ifdef CBZONE_STEREO
#ifdef CBZONE_ANAGLYPH
        @"CBZone Anaglyph";
#else
        @"CBZone Stereo";
#endif
#else
        @"CBZone";
#endif
    gameWindow.contentView = gameView;
#ifdef CBZONE_STEREO
#ifdef CBZONE_ANAGLYPH
    gameWindow.aspectRatio = NSMakeSize(CB_FB_WIDTH, CB_FB_HEIGHT);
    [gameWindow center];
#else
    if (sbs_output)
        {
        gameWindow.collectionBehavior =
            NSWindowCollectionBehaviorFullScreenAuxiliary;
        [gameWindow setFrame:outputScreen.frame display:NO];
        }
    else
        {
        gameWindow.aspectRatio = NSMakeSize(CB_FB_WIDTH * 2, CB_FB_HEIGHT);
        [gameWindow center];
        }
#endif
#else
    gameWindow.aspectRatio = NSMakeSize(CB_FB_WIDTH, CB_FB_HEIGHT);
    [gameWindow center];
#endif
    [gameWindow makeKeyAndOrderFront:nil];
    [gameWindow makeFirstResponder:gameView];
    [NSApp finishLaunching];
    [NSApp activateIgnoringOtherApps:YES];
    start_audio();
    pump_events(NO);
    return 1;
    }

/*******************************************************************************
*
* cb_backend_frame_style - report the macOS cabinet frame style
*
* RETURNS: CB_FRAME_VECTOR.
*/

CbFrameStyle cb_backend_frame_style
    (
    void
    )
    {
    return CB_FRAME_VECTOR;
    }

/*******************************************************************************
*
* cb_backend_present - present a single framebuffer through AppKit
*/

void cb_backend_present
    (
    const CbFramebuffer *framebuffer /* framebuffer to present */
    )
    {
#ifdef CBZONE_STEREO
    cb_backend_present_stereo(framebuffer, framebuffer);
#else
    @autoreleasepool
        {
        [gameView updateFramebuffer:framebuffer];
        [gameView displayIfNeeded];
        pump_events(NO);
        }
#endif
    }

#ifdef CBZONE_STEREO
/*******************************************************************************
*
* cb_backend_present_stereo - present both stereo framebuffers through AppKit
*/

void cb_backend_present_stereo
    (
    const CbFramebuffer *left, /* left-eye framebuffer */
    const CbFramebuffer *right /* right-eye framebuffer */
    )
    {
    @autoreleasepool
        {
        [gameView updateLeftFramebuffer:left rightFramebuffer:right];
        [gameView displayIfNeeded];
        pump_events(NO);
        }
    }
#endif

/*******************************************************************************
*
* cb_backend_poll - dispatch AppKit input and read pending game input
*
* RETURNS: 1 when a key event was reported, otherwise 0.
*/

int cb_backend_poll
    (
    char *key,                 /* output key for a reported event */
    int *x,                    /* output joystick x coordinate */
    int *y                     /* output joystick y coordinate */
    )
    {
    pump_events(NO);
    if (digital_controls)
        {
        int left = (left_forward ? 1 : 0) - (left_reverse ? 1 : 0);
        int right = (right_forward ? 1 : 0) - (right_reverse ? 1 : 0);
        control_x = 500 + (right - left) * 110;
        control_y = 355 - (right + left) * 110;
        }
    *x = control_x;
    *y = control_y;
    if (event_read == event_write)
        return 0;
    if (key)
        *key = event_queue[event_read];
    event_read = (event_read + 1) % sizeof(event_queue);
    return 1;
    }

/*******************************************************************************
*
* cb_backend_set_position - set the native joystick coordinates
*/

void cb_backend_set_position
    (
    int x,                     /* joystick x coordinate */
    int y                      /* joystick y coordinate */
    )
    {
    control_x = x;
    control_y = y;
    }

/*******************************************************************************
*
* cb_backend_audio_event - send a one-shot sound event to the native audio engine
*/

void cb_backend_audio_event
    (
    CbAudioEvent event,        /* sound event */
    float intensity            /* event intensity */
    )
    {
    (void)intensity;
    if (!audio_enabled)
        return;
    if (event == CB_AUDIO_ALERT)
        NSBeep();
    else
        {
        audioEngineEventEnqueue(event, intensity);
        }
    }

/*******************************************************************************
*
* cb_backend_audio_set - apply an audio control in the native backend
*/

void cb_backend_audio_set
    (
    CbAudioParameter parameter, /* audio control */
    float value                 /* control value */
    )
    {
    if (parameter == CB_AUDIO_ENABLED)
        audio_enabled = value != 0.0f;
    audioEngineParamSet(parameter, value);
    }

/*******************************************************************************
*
* cb_backend_wait_for_key - dispatch events until the requested key is seen
*/

void cb_backend_wait_for_key
    (
    char wanted                /* requested key, or zero for any key */
    )
    {
    for (;;)
        {
        char key = 0;
        pump_events(YES);
        if (cb_backend_poll(&key, &control_x, &control_y) &&
            (!wanted || key == wanted))
            return;
        }
    }

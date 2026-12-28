#pragma once

#import <Cocoa/Cocoa.h>

#include "../src/canvas2d.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>

namespace catmac {

enum TrayCmd : NSInteger {
    CMD_COAT_BLACK        = 1001,
    CMD_COAT_ORANGE       = 1002,
    CMD_COAT_CALICO       = 1003,
    CMD_COAT_JIANZHOU     = 1004,
    CMD_SIZE_SMALL        = 1010,
    CMD_SIZE_MEDIUM       = 1011,
    CMD_SIZE_LARGE        = 1012,
    CMD_FPS_AUTO          = 1015,
    CMD_FPS_60            = 1016,
    CMD_FPS_30            = 1017,
    CMD_CUR_CATNIP        = 1030,
    CMD_CUR_NATIVE        = 1031,
    CMD_CUR_CATNIP_STATIC = 1032,
    CMD_CUR_LASER_DOT     = 1033,
    CMD_AUTO_FS           = 1035,
    CMD_AUTOSTART         = 1036,
    CMD_HIDE_CAPTURE      = 1037,
    CMD_FUN_ANIMS         = 1038,
    CMD_TEXT_FADE         = 1039,
    CMD_YARN_ALWAYS       = 1040,
    CMD_YARN_HIDE_FILE    = 1041,
    CMD_YARN_OFF          = 1042,
    CMD_LANG_AUTO         = 1045,
    CMD_LANG_ZH           = 1046,
    CMD_LANG_EN           = 1047,
    CMD_OPACITY_RESET     = 1050,
    CMD_TOGGLE            = 1020,
    CMD_EXIT              = 1021,
};

struct TrayMenuState {
    int coat = 2;              // 0=Black, 1=Orange, 2=Calico, 3=Jianzhou
    int sizeVal = 78;          // 55, 78, 116
    int opacityPct = 100;      // 20..100 continuous custom opacity
    int cursorStyle = 0;       // 0=CatnipWand, 1=Native, 2=CatnipStatic, 3=LaserDot
    int yarnMode = 1;          // 0=Always, 1=HideOnFileDrag, 2=Disabled
    int fpsCap = 0;            // 0=Auto, 60, 30
    int langMode = 0;          // 0=Auto, 1=Zh, 2=En
    bool isEnglish = false;
    bool autoPauseFs = true;
    bool funAnims = true;
    bool textFade = true;
    bool hideCapture = false;
    bool autoStart = false;
    bool userPaused = false;
    bool autoPaused = false;
    bool eventTapActive = false;
    double liveFps = 0.0;
    double worstMs = 0.0;
};

} // namespace catmac

@interface CatTrayMenuDelegate : NSObject <NSMenuDelegate>
@property (nonatomic, assign) std::function<catmac::TrayMenuState()>* stateGetter;
@property (nonatomic, assign) std::function<void(NSInteger)>* onCommand;
@property (nonatomic, assign) std::function<void(int, bool)>* onOpacityChanged;
@property (nonatomic, assign) std::function<void(bool)>* onMenuVisibility;
@property (nonatomic, weak) NSTextField* opacityValueLabel;
- (void)onMenuItemClicked:(id)sender;
- (void)onOpacitySliderChanged:(id)sender;
@end

@implementation CatTrayMenuDelegate

static NSMenuItem* makeItem(NSString* title, NSInteger tag, id target, BOOL checked, BOOL enabled = YES) {
    NSMenuItem* it = [[NSMenuItem alloc] initWithTitle:title
                                                action:(enabled ? @selector(onMenuItemClicked:) : nil)
                                         keyEquivalent:@""];
    it.tag = tag;
    it.target = enabled ? target : nil;
    it.state = checked ? NSControlStateValueOn : NSControlStateValueOff;
    it.enabled = enabled;
    return it;
}

static NSMenuItem* makeSubmenu(NSString* title, NSArray<NSMenuItem*>* children) {
    NSMenuItem* parent = [[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""];
    NSMenu* sub = [[NSMenu alloc] initWithTitle:title];
    sub.autoenablesItems = NO;
    for (NSMenuItem* c in children) [sub addItem:c];
    parent.submenu = sub;
    return parent;
}

- (void)menuWillOpen:(NSMenu*)menu {
    (void)menu;
    if (self.onMenuVisibility && *self.onMenuVisibility) {
        (*self.onMenuVisibility)(true);
    }
}

- (void)menuDidClose:(NSMenu*)menu {
    (void)menu;
    if (self.onMenuVisibility && *self.onMenuVisibility) {
        (*self.onMenuVisibility)(false);
    }
}

- (void)menuNeedsUpdate:(NSMenu*)menu {
    [menu removeAllItems];
    if (!self.stateGetter || !(*self.stateGetter)) return;

    catmac::TrayMenuState st = (*self.stateGetter)();
    BOOL en = st.isEnglish ? YES : NO;

    // Live status header (non-clickable small status readout)
    NSString* statusText = nil;
    if (st.userPaused) {
        statusText = en ? @"CatCursor · Paused" : @"猫猫光标 · 已暂停";
    } else if (st.autoPaused) {
        statusText = en ? @"CatCursor · Fullscreen Silent" : @"猫猫光标 · 全屏自动静默中";
    } else if (st.liveFps > 0.5) {
        statusText = [NSString stringWithFormat:(en ? @"CatCursor · %.1f fps (worst %.1f ms)"
                                                    : @"猫猫光标 · %.1f fps (峰值 %.1f ms)"),
                                                st.liveFps, st.worstMs];
    } else {
        statusText = en ? @"CatCursor · Native (0 MiB VRAM)" : @"猫猫光标 · 原生零显存";
    }
    [menu addItem:makeItem(statusText, 0, self, NO, NO)];
    [menu addItem:[NSMenuItem separatorItem]];

    // Group 1: Appearance & Behavior cascading submenus (1:1 parity with Windows v1.1.4)
    [menu addItem:makeSubmenu(en ? @"Cat Coat" : @"猫咪花色", @[
        makeItem(en ? @"Black"    : @"黑猫",   catmac::CMD_COAT_BLACK,    self, st.coat == 0),
        makeItem(en ? @"Orange"   : @"橘猫",   catmac::CMD_COAT_ORANGE,   self, st.coat == 1),
        makeItem(en ? @"Calico"   : @"三花猫", catmac::CMD_COAT_CALICO,   self, st.coat == 2),
        makeItem(en ? @"Jianzhou" : @"简州猫", catmac::CMD_COAT_JIANZHOU, self, st.coat == 3),
    ])];

    [menu addItem:makeSubmenu(en ? @"Cat Size" : @"猫咪尺寸", @[
        makeItem(en ? @"Small"  : @"小", catmac::CMD_SIZE_SMALL,  self, st.sizeVal == 55),
        makeItem(en ? @"Medium" : @"中", catmac::CMD_SIZE_MEDIUM, self, st.sizeVal == 78),
        makeItem(en ? @"Large"  : @"大", catmac::CMD_SIZE_LARGE,  self, st.sizeVal == 116),
    ])];

    // Custom continuous 20%..100% native NSSlider inside the cascading Opacity submenu
    {
        int curOp = std::clamp(st.opacityPct, 20, 100);
        NSView* container = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 208, 32)];

        NSSlider* slider = [[NSSlider alloc] initWithFrame:NSMakeRect(14, 7, 138, 18)];
        slider.minValue = 20.0;
        slider.maxValue = 100.0;
        slider.doubleValue = static_cast<double>(curOp);
        slider.continuous = YES;
        slider.controlSize = NSControlSizeSmall;
        slider.target = self;
        slider.action = @selector(onOpacitySliderChanged:);
        [container addSubview:slider];

        NSTextField* valLabel = [NSTextField labelWithString:[NSString stringWithFormat:@"%d%%", curOp]];
        valLabel.frame = NSMakeRect(156, 7, 40, 18);
        valLabel.alignment = NSTextAlignmentRight;
        valLabel.font = [NSFont monospacedDigitSystemFontOfSize:12.0 weight:NSFontWeightMedium];
        valLabel.textColor = [NSColor labelColor];
        [container addSubview:valLabel];
        self.opacityValueLabel = valLabel;

        NSMenuItem* sliderItem = [[NSMenuItem alloc] initWithTitle:@"" action:nil keyEquivalent:@""];
        sliderItem.view = container;

        NSMenuItem* resetItem = makeItem(en ? @"Reset to 100%" : @"恢复默认 (100%)",
                                         catmac::CMD_OPACITY_RESET, self, curOp == 100);

        [menu addItem:makeSubmenu(en ? @"Opacity" : @"全局透明度", @[
            sliderItem,
            [NSMenuItem separatorItem],
            resetItem,
        ])];
    }

    [menu addItem:makeSubmenu(en ? @"Cursor Style" : @"指针样式", @[
        makeItem(en ? @"Catnip Wand (Flex)"    : @"绿色逗猫棒 (弹性)", catmac::CMD_CUR_CATNIP,        self, st.cursorStyle == 0),
        makeItem(en ? @"Catnip Wand (Static)"  : @"绿色逗猫棒 (静态)", catmac::CMD_CUR_CATNIP_STATIC, self, st.cursorStyle == 2),
        makeItem(en ? @"Red Laser Dot"         : @"小红点激光笔",      catmac::CMD_CUR_LASER_DOT,     self, st.cursorStyle == 3),
        makeItem(en ? @"Native macOS Cursor"   : @"保留系统指针",      catmac::CMD_CUR_NATIVE,        self, st.cursorStyle == 1),
    ])];

    [menu addItem:makeSubmenu(en ? @"Drag Yarn Ball" : @"拖动毛线球", @[
        makeItem(en ? @"Hide on File Drag"    : @"拖动文件时隐藏", catmac::CMD_YARN_HIDE_FILE, self, st.yarnMode == 1),
        makeItem(en ? @"Always Show"          : @"始终显示",       catmac::CMD_YARN_ALWAYS,    self, st.yarnMode == 0),
        makeItem(en ? @"Off (Push Pose Only)" : @"仅伸爪推动",     catmac::CMD_YARN_OFF,       self, st.yarnMode == 2),
    ])];

    [menu addItem:makeSubmenu(en ? @"Frame Rate Cap" : @"刷新率上限", @[
        makeItem(en ? @"Auto (Adaptive)" : @"自动高刷", catmac::CMD_FPS_AUTO, self, st.fpsCap == 0),
        makeItem(@"60 FPS",                              catmac::CMD_FPS_60,   self, st.fpsCap == 60),
        makeItem(@"30 FPS",                              catmac::CMD_FPS_30,   self, st.fpsCap == 30),
    ])];

    [menu addItem:[NSMenuItem separatorItem]];

    // Group 2: Checkmark toggles
    [menu addItem:makeItem(en ? @"Auto-Pause in Fullscreen"  : @"全屏/游戏自动静默",     catmac::CMD_AUTO_FS,      self, st.autoPauseFs)];
    [menu addItem:makeItem(en ? @"Playful Animations"        : @"趣味互动彩蛋",          catmac::CMD_FUN_ANIMS,    self, st.funAnims)];
    [menu addItem:makeItem(en ? @"Auto-Fade on Text Select"  : @"选字/输入时自动半透明", catmac::CMD_TEXT_FADE,    self, st.textFade)];
    [menu addItem:makeItem(en ? @"Hide from Screen Capture"  : @"截图/录屏时隐藏",       catmac::CMD_HIDE_CAPTURE, self, st.hideCapture)];
    [menu addItem:makeItem(en ? @"Launch at Login"           : @"开机自启动",            catmac::CMD_AUTOSTART,    self, st.autoStart)];

    [menu addItem:[NSMenuItem separatorItem]];

    // Group 3: Language + Pause/Resume + Quit
    [menu addItem:makeSubmenu(en ? @"Language / 语言" : @"语言 / Language", @[
        makeItem(en ? @"Auto (System)" : @"跟随系统", catmac::CMD_LANG_AUTO, self, st.langMode == 0),
        makeItem(@"简体中文",                          catmac::CMD_LANG_ZH,   self, st.langMode == 1),
        makeItem(@"English",                           catmac::CMD_LANG_EN,   self, st.langMode == 2),
    ])];

    NSString* pauseTitle = st.userPaused ? (en ? @"Resume Cat" : @"恢复猫猫")
                                         : (en ? @"Pause Cat"  : @"暂停猫猫");
    [menu addItem:makeItem(pauseTitle, catmac::CMD_TOGGLE, self, NO)];
    [menu addItem:makeItem(en ? @"Quit" : @"退出", catmac::CMD_EXIT, self, NO)];
}

- (void)onMenuItemClicked:(id)sender {
    NSMenuItem* item = (NSMenuItem*)sender;
    if (self.onCommand && *self.onCommand) {
        (*self.onCommand)(item.tag);
    }
}

- (void)onOpacitySliderChanged:(id)sender {
    NSSlider* slider = (NSSlider*)sender;
    int pct = std::clamp(static_cast<int>(std::lround(slider.doubleValue)), 20, 100);
    if (self.opacityValueLabel) {
        self.opacityValueLabel.stringValue = [NSString stringWithFormat:@"%d%%", pct];
    }
    NSEvent* ev = [NSApp currentEvent];
    bool isFinal = (!ev || ev.type == NSEventTypeLeftMouseUp || ev.type == NSEventTypeOtherMouseUp);
    if (self.onOpacityChanged && *self.onOpacityChanged) {
        (*self.onOpacityChanged)(pct, isFinal);
    }
}

@end

namespace catmac {

// Native macOS Menu Bar status item + cascading NSMenu (zero resident UI memory,
// automatic Light/Dark/Liquid Glass appearance on macOS 12..26).
class MacTrayMenu {
public:
    ~MacTrayMenu() { destroy(); }

    void create(std::function<TrayMenuState()> getter,
                std::function<void(NSInteger)> onCmd,
                std::function<void(int, bool)> onOpacity,
                std::function<void(bool)> onVis) {
        stateGetter_ = std::move(getter);
        onCommand_ = std::move(onCmd);
        onOpacityChanged_ = std::move(onOpacity);
        onVisibility_ = std::move(onVis);

        statusItem_ = [[NSStatusBar systemStatusBar] statusItemWithLength:NSVariableStatusItemLength];
        if (!statusItem_) return;

        NSImage* icon = createTemplateCatIcon();
        statusItem_.button.image = icon;
        statusItem_.button.toolTip = @"CatCursor";

        delegate_ = [[CatTrayMenuDelegate alloc] init];
        delegate_.stateGetter = &stateGetter_;
        delegate_.onCommand = &onCommand_;
        delegate_.onOpacityChanged = &onOpacityChanged_;
        delegate_.onMenuVisibility = &onVisibility_;

        menu_ = [[NSMenu alloc] initWithTitle:@"CatCursor"];
        menu_.autoenablesItems = NO;
        menu_.delegate = delegate_;
        statusItem_.menu = menu_;
    }

    void updateTooltip(const std::string& utf8Tip) {
        if (!statusItem_ || !statusItem_.button) return;
        NSString* s = [NSString stringWithUTF8String:utf8Tip.c_str()];
        if (s) statusItem_.button.toolTip = s;
    }

    void destroy() {
        if (statusItem_) {
            [[NSStatusBar systemStatusBar] removeStatusItem:statusItem_];
            statusItem_ = nil;
        }
        menu_ = nil;
        delegate_ = nil;
    }

private:
    // Crisp monochrome 18x18pt @2x Retina template cat-head silhouette rendered via Canvas2D.
    static NSImage* createTemplateCatIcon() {
        constexpr int S = 36; // 18pt * 2x
        CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGBitmapInfo bi = static_cast<CGBitmapInfo>(kCGBitmapByteOrder32Little) |
                          static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedFirst);
        CGContextRef ctx = CGBitmapContextCreate(nullptr, S, S, 8, S * 4, cs, bi);
        CGColorSpaceRelease(cs);
        if (!ctx) return nil;
        auto* px = static_cast<uint32_t*>(CGBitmapContextGetData(ctx));
        std::memset(px, 0, static_cast<size_t>(S) * S * 4);

        cat::Canvas2D c;
        c.resize(S, S, px);
        c.scale(2.0, 2.0); // draw in 18x18 logical pt

        // Cat silhouette (template uses alpha channel)
        c.setFillStyle(cat::RGBA{0, 0, 0, 255});
        // Left & right pointy ears
        c.beginPath();
        c.moveTo(3.2, 8.6);
        c.lineTo(2.4, 2.2);
        c.lineTo(7.4, 5.2);
        c.closePath();
        c.fill();

        c.beginPath();
        c.moveTo(14.8, 8.6);
        c.lineTo(15.6, 2.2);
        c.lineTo(10.6, 5.2);
        c.closePath();
        c.fill();

        // Chubby cat head ellipse
        c.beginPath();
        c.ellipse(9.0, 10.6, 6.7, 5.4, 0.0, 0.0, cat::TAU);
        c.fill();

        // Carve out cute eyes by clearing alpha on two tiny ovals (pure CPU cutout)
        auto clearOval = [&](double cx, double cy, double rx, double ry) {
            for (int y = 0; y < S; ++y) {
                double ly = (y + 0.5) * 0.5;
                for (int x = 0; x < S; ++x) {
                    double lx = (x + 0.5) * 0.5;
                    double d = ((lx - cx) * (lx - cx)) / (rx * rx) + ((ly - cy) * (ly - cy)) / (ry * ry);
                    if (d < 1.0) {
                        double edge = std::clamp((d - 0.55) / 0.45, 0.0, 1.0);
                        uint32_t p = px[y * S + x];
                        uint32_t a = static_cast<uint32_t>(((p >> 24) & 0xFFu) * edge);
                        px[y * S + x] = (a << 24);
                    }
                }
            }
        };
        clearOval(6.4, 10.4, 1.25, 1.45);
        clearOval(11.6, 10.4, 1.25, 1.45);

        CGImageRef cgImg = CGBitmapContextCreateImage(ctx);
        CGContextRelease(ctx);
        if (!cgImg) return nil;

        NSImage* img = [[NSImage alloc] initWithCGImage:cgImg size:NSMakeSize(18.0, 18.0)];
        CGImageRelease(cgImg);
        [img setTemplate:YES];
        return img;
    }

    NSStatusItem* statusItem_ = nil;
    NSMenu* menu_ = nil;
    CatTrayMenuDelegate* delegate_ = nil;
    std::function<TrayMenuState()> stateGetter_;
    std::function<void(NSInteger)> onCommand_;
    std::function<void(int, bool)> onOpacityChanged_;
    std::function<void(bool)> onVisibility_;
};

} // namespace catmac

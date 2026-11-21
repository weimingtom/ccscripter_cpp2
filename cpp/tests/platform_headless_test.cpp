// =============================================================================
//  cpp/tests/platform_headless_test.cpp
//  無頭（headless）プラットフォームバックエンドのテスト。
//  Application / Window / View / Menu / Controls / Dialog / Audio / Movie を、
//  実際のウインドウを開かずに検証する。
//
//  ここでの「描画」はすべて Image（裏画面）への合成結果で確認する。
// =============================================================================
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

#include "Foundation.h"

#include "test_support.h"

namespace {

// 環境変数の設定／復元（TY_FILEPANEL_AUTO_PATH 用）。
bool setEnvironmentVariable(const char* name, const char* value) {
#ifdef _WIN32
    return _putenv_s(name, value) == 0;
#else
    return ::setenv(name, value, 1) == 0;
#endif
}

// イベント受信と描画を記録するビュー。
class RecordingView : public ty::View {
public:
    RecordingView() = default;
    explicit RecordingView(ty::Rect frame) : ty::View(frame) {}

    std::string className() const override { return "RecordingView"; }

    void drawRect(ty::Rect rect) override {
        ++drawCount;
        if (rect.size.width <= 0.0 || rect.size.height <= 0.0) return;
        ty::graphics::fillRect(rect, drawColor);
    }
    bool isOpaque() const override { return true; }
    bool acceptsFirstResponder() const override { return acceptsFirstResponderFlag; }

    void mouseDown(ty::Event* event) override {
        ++mouseDownCount;
        lastMouse = event->locationInWindow();
    }
    void mouseUp(ty::Event*) override { ++mouseUpCount; }
    void mouseMoved(ty::Event*) override { ++mouseMovedCount; }
    void rightMouseDown(ty::Event*) override { ++rightMouseDownCount; }
    void keyDown(ty::Event* event) override {
        ++keyDownCount;
        lastKeyCode = event->keyCode();
    }
    void scrollWheel(ty::Event* event) override {
        ++scrollCount;
        lastDeltaY = event->deltaY();
    }
    void flagsChanged(ty::Event*) override { ++flagsCount; }

    ty::Color drawColor = ty::Color::redColor();
    bool acceptsFirstResponderFlag = false;

    int drawCount = 0;
    int mouseDownCount = 0;
    int mouseUpCount = 0;
    int mouseMovedCount = 0;
    int rightMouseDownCount = 0;
    int keyDownCount = 0;
    int scrollCount = 0;
    int flagsCount = 0;
    int lastKeyCode = 0;
    double lastDeltaY = 0.0;
    ty::Point lastMouse;
};

// -----------------------------------------------------------------------------
// Application（原 NSApplication / NSApp）
// -----------------------------------------------------------------------------
void testApplication() {
    ty::Application& app = ty::Application::shared();
    // 原 NSApp は単一インスタンス
    TS_CHECK(&ty::Application::shared() == &app);

    TS_CHECK(app.isHeadless());
    TS_CHECK(ty::platform::isHeadless());
    TS_CHECK(!app.appKitVersionString().empty());
    TS_CHECK_EQ(ty::platform::applicationName(), std::string("CCScripter"));
    TS_CHECK_EQ(ty::platform::platformName(), std::string("headless"));
    TS_CHECK(ty::platform::isAppKitVersionAtLeast(800.0));
    TS_CHECK(!ty::platform::isAppKitVersionAtLeast(900.0));
    TS_CHECK(!ty::platform::mainBundlePath().empty());
    TS_CHECK(!ty::platform::loadNibNamed("MainMenu", nullptr));

    // 画面サイズ（原 VSCREEN 既定 = 640x480）
    const ty::Size screen = app.mainScreenSize();
    TS_CHECK_EQ(screen.width, 640.0);
    TS_CHECK_EQ(screen.height, 480.0);

    // mainWindow / keyWindow のブックキーピング
    const ty::Ptr<ty::Window> window = ty::make<ty::Window>();
    app.setMainWindow(window);
    TS_CHECK(app.mainWindow() == window.get());
    // 原 -setMainWindow: はキーウインドウにもなる
    TS_CHECK(app.keyWindow() == window.get());
    TS_CHECK_EQ(app.windows().size(), static_cast<size_t>(1));
    app.addWindow(window);  // 重複登録しない
    TS_CHECK_EQ(app.windows().size(), static_cast<size_t>(1));

    const ty::Ptr<ty::Window> second = ty::make<ty::Window>();
    app.addWindow(second);
    TS_CHECK_EQ(app.windows().size(), static_cast<size_t>(2));
    app.setKeyWindow(second);
    TS_CHECK(app.keyWindow() == second.get());

    app.removeWindow(second);
    TS_CHECK_EQ(app.windows().size(), static_cast<size_t>(1));
    TS_CHECK(app.keyWindow() == nullptr);

    app.removeWindow(window);
    TS_CHECK_EQ(app.windows().size(), static_cast<size_t>(0));
    TS_CHECK(app.mainWindow() == nullptr);
    TS_CHECK(app.keyWindow() == nullptr);

    // stepEventLoop はスケジューラを 1 ステップ進める（戻り値は isRunning）
    {
        ty::Object owner;
        int count = 0;
        ty::performLater(&owner, 0.0, [&count] { ++count; });
        TS_CHECK_EQ(app.stepEventLoop(0.5), app.isRunning());
        TS_CHECK_EQ(count, 1);
        ty::cancelPerformRequests(&owner);
    }

    // terminate / exitCode
    app.setExitCode(7);
    TS_CHECK_EQ(app.exitCode(), 7);
    app.terminate();
    TS_CHECK(!app.isRunning());
    TS_CHECK_EQ(app.exitCode(), 0);
    app.stop();
    TS_CHECK(!app.isRunning());

    // run() は予定が尽きたら戻る（無頭では永久に回らない）
    {
        ty::Object owner;
        int count = 0;
        ty::performLater(&owner, 0.0, [&count] { ++count; });
        TS_CHECK_EQ(app.run(0, nullptr), 0);
        TS_CHECK_EQ(count, 1);
        TS_CHECK(!app.isRunning());
        ty::cancelPerformRequests(&owner);
    }
}

// -----------------------------------------------------------------------------
// プラットフォームサービス（beep / 画面サイズ / カーソル）
// -----------------------------------------------------------------------------
void testPlatformServices() {
    ty::platform::Services& services = ty::platform::services();

    // 原 NSBeep はサービスへ委譲される
    const std::function<void()> savedBeep = services.beep;
    int beepCount = 0;
    services.beep = [&beepCount] { ++beepCount; };
    ty::beep();
    TS_CHECK_EQ(beepCount, 1);
    services.beep = savedBeep;

    // 画面サイズの差し替えが Application に反映される
    const std::function<ty::Size()> savedScreen = services.screenSize;
    services.screenSize = [] { return ty::makeSize(800.0, 600.0); };
    TS_CHECK_EQ(ty::Application::shared().mainScreenSize().width, 800.0);
    TS_CHECK_EQ(ty::Application::shared().mainScreenSize().height, 600.0);
    services.screenSize = savedScreen;

    // カーソル（原 NSCursor）
    const std::function<void(bool)> savedCursor = services.setCursorHidden;
    int cursorCalls = 0;
    bool lastHidden = false;
    services.setCursorHidden = [&cursorCalls, &lastHidden](bool hidden) {
        ++cursorCalls;
        lastHidden = hidden;
    };
    ty::Cursor::setHidden(true);
    TS_CHECK(ty::Cursor::isHidden());
    TS_CHECK_EQ(cursorCalls, 1);
    TS_CHECK(lastHidden);
    ty::Cursor::setHidden(false);
    TS_CHECK(!ty::Cursor::isHidden());
    TS_CHECK_EQ(cursorCalls, 2);
    services.setCursorHidden = savedCursor;

    // 無頭サービスへ戻す（terminate は Application を止める）
    ty::platform::installHeadlessServices();
    TS_CHECK_EQ(ty::platform::services().screenSize().width, 640.0);
    ty::Application::shared().stop();
    ty::platform::services().terminate();
    TS_CHECK(!ty::Application::shared().isRunning());
}

// -----------------------------------------------------------------------------
// Window（原 NSWindow）
// -----------------------------------------------------------------------------
void testWindow() {
    ty::Window window;  // 既定 640x480
    // 内容ビューは自動生成される（原 NSWindow と同じ）
    TS_CHECK(window.contentView() != nullptr);
    TS_CHECK_EQ(window.contentView()->frame().size.width, 640.0);
    TS_CHECK_EQ(window.contentSize().width, 640.0);
    TS_CHECK(!window.isVisible());
    TS_CHECK_EQ(window.title(), std::string());

    // setContentView
    const ty::Ptr<RecordingView> content = ty::make<RecordingView>();
    window.setContentView(content);
    TS_CHECK(window.contentView() == content);
    TS_CHECK(content->window() == &window);
    TS_CHECK_EQ(content->frame().size.width, 640.0);

    // setContentSize / setFrame（内容ビューは内容サイズに追従する）
    window.setContentSize(ty::makeSize(100.0, 50.0));
    TS_CHECK_EQ(window.frame().size.width, 100.0);
    TS_CHECK_EQ(window.frame().size.height, 50.0);
    TS_CHECK_EQ(content->frame().size.width, 100.0);
    TS_CHECK_EQ(content->frame().size.height, 50.0);
    window.setFrame(ty::makeRect(5.0, 6.0, 32.0, 16.0), false);
    TS_CHECK_EQ(window.frame().origin.x, 5.0);
    TS_CHECK_EQ(content->frame().size.width, 32.0);
    TS_CHECK_EQ(content->frame().size.height, 16.0);

    // title / level / 可視状態
    window.setTitle("main");
    TS_CHECK_EQ(window.title(), std::string("main"));
    window.setLevel(ty::WindowLevel::Floating);
    TS_CHECK(window.level() == ty::WindowLevel::Floating);
    TS_CHECK(window.canBecomeKeyWindow());
    TS_CHECK(window.canBecomeMainWindow());
    window.orderFront();
    TS_CHECK(window.isVisible());
    window.orderOut();
    TS_CHECK(!window.isVisible());
    window.makeKeyAndOrderFront();
    TS_CHECK(window.isVisible());
    window.close();
    TS_CHECK(!window.isVisible());

    // display() は内容ビューを裏画面へ合成する
    window.orderFront();
    window.display();
    const ty::Ptr<ty::Image> backing = window.backingImage();
    TS_CHECK(backing != nullptr);
    TS_CHECK_EQ(backing->width(), 32);
    TS_CHECK_EQ(backing->height(), 16);
    TS_CHECK(backing->bitmap()->colorAt(1, 1) == ty::Color::redColor());
    TS_CHECK_EQ(content->drawCount > 0, true);

    // screenshot() は BMP を返す
    const ty::Data screenshot = window.screenshot();
    TS_CHECK(screenshot.length() > 54);
    TS_CHECK_EQ(ty::ImageCodec::sniffFormat(screenshot), std::string("BMP"));
    const ty::Ptr<ty::Bitmap> decoded = ty::ImageCodec::decode(screenshot);
    TS_CHECK(decoded != nullptr);
    TS_CHECK_EQ(decoded->width(), 32);
    TS_CHECK_EQ(decoded->height(), 16);

    // イベント配送：hitTest で最深のビューへ届く
    ty::Window eventWindow(ty::makeRect(0.0, 0.0, 100.0, 100.0));
    const ty::Ptr<RecordingView> root =
        ty::make<RecordingView>(ty::makeRect(0.0, 0.0, 100.0, 100.0));
    eventWindow.setContentView(root);
    const ty::Ptr<RecordingView> child =
        ty::make<RecordingView>(ty::makeRect(10.0, 10.0, 20.0, 20.0));
    root->addSubview(child);

    eventWindow.sendMouseDown(ty::makePoint(15.0, 15.0));
    TS_CHECK_EQ(child->mouseDownCount, 1);
    TS_CHECK_EQ(root->mouseDownCount, 0);
    TS_CHECK_NEAR(child->lastMouse.x, 15.0, 1e-9);
    TS_CHECK_NEAR(child->lastMouse.y, 15.0, 1e-9);

    eventWindow.sendMouseUp(ty::makePoint(15.0, 15.0));
    TS_CHECK_EQ(child->mouseUpCount, 1);
    eventWindow.sendMouseMoved(ty::makePoint(15.0, 15.0));
    TS_CHECK_EQ(child->mouseMovedCount, 1);
    eventWindow.sendRightMouseDown(ty::makePoint(15.0, 15.0));
    TS_CHECK_EQ(child->rightMouseDownCount, 1);

    // 子の外側は内容ビューが受け取る
    eventWindow.sendMouseDown(ty::makePoint(1.0, 1.0));
    TS_CHECK_EQ(root->mouseDownCount, 1);

    // キー入力はファーストレスポンダへ（無ければ内容ビュー）
    eventWindow.sendKeyDown(65);
    TS_CHECK_EQ(root->keyDownCount, 1);
    TS_CHECK_EQ(root->lastKeyCode, 65);

    eventWindow.makeFirstResponder(child);
    TS_CHECK(eventWindow.firstResponder() == child);
    eventWindow.sendKeyDown(66);
    TS_CHECK_EQ(child->keyDownCount, 1);
    TS_CHECK_EQ(child->lastKeyCode, 66);

    // acceptsFirstResponder なビューはクリックでファーストレスポンダを奪う
    root->acceptsFirstResponderFlag = true;
    eventWindow.makeFirstResponder(nullptr);
    TS_CHECK(eventWindow.firstResponder() == nullptr);
    eventWindow.sendMouseDown(ty::makePoint(1.0, 1.0));
    TS_CHECK(eventWindow.firstResponder() == root);

    // scrollWheel / flagsChanged もファーストレスポンダ優先
    eventWindow.sendScrollWheel(3.0);
    TS_CHECK_EQ(root->scrollCount, 1);
    TS_CHECK_NEAR(root->lastDeltaY, 3.0, 1e-9);
    eventWindow.sendFlagsChanged(ty::ShiftKeyMask);
    TS_CHECK_EQ(root->flagsCount, 1);
}

// -----------------------------------------------------------------------------
// View（原 NSView）
// -----------------------------------------------------------------------------
void testView() {
    ty::View view(ty::makeRect(1.0, 2.0, 10.0, 20.0));
    TS_CHECK_EQ(view.frame().origin.x, 1.0);
    TS_CHECK_EQ(view.bounds().origin.x, 0.0);
    TS_CHECK_EQ(view.bounds().size.width, 10.0);
    TS_CHECK_EQ(view.frameSize().height, 20.0);
    TS_CHECK(view.needsDisplay());  // 既定は true
    TS_CHECK(!view.isOpaque());
    TS_CHECK(!view.isFlipped());
    TS_CHECK(view.window() == nullptr);
    TS_CHECK(view.superview() == nullptr);

    // 階層
    const ty::Ptr<ty::View> parent = ty::make<ty::View>(ty::makeRect(0.0, 0.0, 100.0, 100.0));
    const ty::Ptr<ty::View> child = ty::make<ty::View>(ty::makeRect(10.0, 20.0, 30.0, 40.0));
    parent->addSubview(child);
    TS_CHECK_EQ(parent->subviews().size(), static_cast<size_t>(1));
    TS_CHECK(child->superview() == parent.get());
    parent->addSubview(child);  // 重複追加しない
    TS_CHECK_EQ(parent->subviews().size(), static_cast<size_t>(1));

    // 別の親へ付け替えると元の親から外れる
    const ty::Ptr<ty::View> otherParent = ty::make<ty::View>(ty::makeRect(0.0, 0.0, 50.0, 50.0));
    otherParent->addSubview(child);
    TS_CHECK_EQ(parent->subviews().size(), static_cast<size_t>(0));
    TS_CHECK(child->superview() == otherParent.get());

    // removeFromSuperview
    child->removeFromSuperview();
    TS_CHECK(child->superview() == nullptr);
    TS_CHECK_EQ(otherParent->subviews().size(), static_cast<size_t>(0));
    child->removeFromSuperview();  // 二重呼び出しでも安全

    // hitTest は最深（最後に追加した）ビューを返す
    const ty::Ptr<ty::View> back = ty::make<ty::View>(ty::makeRect(0.0, 0.0, 100.0, 100.0));
    const ty::Ptr<ty::View> front = ty::make<ty::View>(ty::makeRect(0.0, 0.0, 100.0, 100.0));
    back->addSubview(front);
    TS_CHECK(back->hitTest(ty::makePoint(5.0, 5.0)) == front.get());
    TS_CHECK(back->hitTest(ty::makePoint(-5.0, 5.0)) == nullptr);
    // 非表示ビューは当たらない
    front->setHidden(true);
    TS_CHECK(back->hitTest(ty::makePoint(5.0, 5.0)) == back.get());
    front->setHidden(false);
    TS_CHECK(back->hitTest(ty::makePoint(5.0, 5.0)) == front.get());

    // convertPoint / convertRect（fromView == nullptr はウインドウ座標）
    const ty::Ptr<ty::View> rootView = ty::make<ty::View>(ty::makeRect(0.0, 0.0, 100.0, 100.0));
    const ty::Ptr<ty::View> subView = ty::make<ty::View>(ty::makeRect(10.0, 20.0, 30.0, 30.0));
    rootView->addSubview(subView);

    // convertPoint:fromView: は「fromView の座標系 → 自分の座標系」への変換。
    // fromView == nullptr は「ウインドウ座標から」の変換（Cocoa と同じ意味）。
    const ty::Point inSub = subView->convertPoint(ty::makePoint(10.0, 20.0), nullptr);
    TS_CHECK_EQ(inSub.x, 0.0);
    TS_CHECK_EQ(inSub.y, 0.0);
    // ルート（原点 0,0）ではウインドウ座標と一致する
    const ty::Point rootWindow = rootView->convertPoint(ty::makePoint(10.0, 20.0), nullptr);
    TS_CHECK_EQ(rootWindow.x, 10.0);
    TS_CHECK_EQ(rootWindow.y, 20.0);
    // fromView を指定すると、その座標系から自分への変換になる
    const ty::Point fromRoot = subView->convertPoint(ty::makePoint(5.0, 5.0), rootView.get());
    TS_CHECK_EQ(fromRoot.x, -5.0);
    TS_CHECK_EQ(fromRoot.y, -15.0);
    // 自分の座標 → ウインドウ座標
    TS_CHECK_EQ(subView->convertPointToWindow(ty::makePoint(1.0, 2.0)).x, 11.0);
    TS_CHECK_EQ(subView->convertPointToWindow(ty::makePoint(1.0, 2.0)).y, 22.0);
    TS_CHECK_EQ(subView->convertPointFromWindow(ty::makePoint(1.0, 2.0)).x, -9.0);
    // convertRect は origin だけ変換し、size は保つ
    const ty::Rect converted = subView->convertRect(ty::makeRect(10.0, 20.0, 4.0, 6.0), nullptr);
    TS_CHECK_EQ(converted.origin.x, 0.0);
    TS_CHECK_EQ(converted.origin.y, 0.0);
    TS_CHECK_EQ(converted.size.width, 4.0);
    TS_CHECK_EQ(converted.size.height, 6.0);

    // lockFocus / unlockFocus の対応（対応しない unlock は無害）
    TS_CHECK(ty::graphics::currentTarget() == nullptr);
    rootView->lockFocus();
    TS_CHECK(ty::graphics::currentTarget() == rootView->backingImage().get());
    rootView->unlockFocus();
    TS_CHECK(ty::graphics::currentTarget() == nullptr);
    rootView->unlockFocus();
    TS_CHECK(ty::graphics::currentTarget() == nullptr);

    // needsDisplay は親へ伝播する
    rootView->setNeedsDisplay(false);
    TS_CHECK(!rootView->needsDisplay());
    subView->setNeedsDisplay(true);
    TS_CHECK(subView->needsDisplay());
    TS_CHECK(rootView->needsDisplay());
    rootView->setNeedsDisplay(false);
    subView->setNeedsDisplay(false);

    // directDrawImage は現在の描画先へ Copy 合成する
    const ty::Ptr<ty::Image> redImage = ty::Image::imageWithSize(2, 2);
    redImage->fillWithColor(ty::Color::redColor());
    rootView->lockFocus();
    rootView->directDrawImage(redImage, ty::makeRect(0.0, 0.0, 2.0, 2.0),
                              ty::makeRect(0.0, 0.0, 2.0, 2.0));
    rootView->unlockFocus();
    TS_CHECK(rootView->backingImage()->bitmap()->colorAt(0, 0) == ty::Color::redColor());
    TS_CHECK_EQ(rootView->backingImage()->bitmap()->colorAt(5, 5).alpha255(), 0);

    // 既定のイベントハンドラは nextResponder へ転送する
    const ty::Ptr<RecordingView> receiver = ty::make<RecordingView>();
    const ty::Ptr<ty::View> forwarder = ty::make<ty::View>();
    forwarder->setNextResponder(receiver.get());
    TS_CHECK(forwarder->nextResponder() == receiver.get());

    ty::Event mouseDown(ty::Event::Type::LeftMouseDown);
    forwarder->mouseDown(&mouseDown);
    TS_CHECK_EQ(receiver->mouseDownCount, 1);
    ty::Event mouseUp(ty::Event::Type::LeftMouseUp);
    forwarder->mouseUp(&mouseUp);
    TS_CHECK_EQ(receiver->mouseUpCount, 1);
    ty::Event keyDown(ty::Event::Type::KeyDown);
    forwarder->keyDown(&keyDown);
    TS_CHECK_EQ(receiver->keyDownCount, 1);
    ty::Event scroll(ty::Event::Type::ScrollWheel);
    forwarder->scrollWheel(&scroll);
    TS_CHECK_EQ(receiver->scrollCount, 1);
    ty::Event flags(ty::Event::Type::FlagsChanged);
    forwarder->flagsChanged(&flags);
    TS_CHECK_EQ(receiver->flagsCount, 1);

    // directDrawImage に nullptr を渡しても落ちない
    rootView->directDrawImage(nullptr, ty::makeRect(0.0, 0.0, 1.0, 1.0),
                              ty::makeRect(0.0, 0.0, 1.0, 1.0));
}

// -----------------------------------------------------------------------------
// Menu / MenuItem（原 NSMenu / NSMenuItem）
// -----------------------------------------------------------------------------
void testMenu() {
    const ty::Ptr<ty::Menu> menu = ty::make<ty::Menu>("File");
    TS_CHECK_EQ(menu->title(), std::string("File"));
    TS_CHECK_EQ(menu->numberOfItems(), static_cast<size_t>(0));

    int actionCount = 0;
    const ty::Ptr<ty::MenuItem> first = menu->addItem("Open", [&actionCount] { ++actionCount; });
    TS_CHECK(first != nullptr);
    TS_CHECK_EQ(menu->numberOfItems(), static_cast<size_t>(1));
    TS_CHECK(menu->itemAtIndex(0) == first);
    TS_CHECK(menu->itemAtIndex(99) == nullptr);  // 範囲外は nil

    // insertItem は範囲外のインデックスを末尾へ丸める
    const ty::Ptr<ty::MenuItem> quit = ty::make<ty::MenuItem>("Quit");
    menu->insertItem(quit, 99);
    TS_CHECK_EQ(menu->numberOfItems(), static_cast<size_t>(2));
    TS_CHECK(menu->itemAtIndex(1) == quit);
    const ty::Ptr<ty::MenuItem> fresh = ty::make<ty::MenuItem>("New");
    menu->insertItem(fresh, 0);
    TS_CHECK(menu->itemAtIndex(0) == fresh);

    // removeItemAtIndex（範囲外は無視）
    menu->removeItemAtIndex(99);
    TS_CHECK_EQ(menu->numberOfItems(), static_cast<size_t>(3));
    menu->removeItemAtIndex(0);
    TS_CHECK_EQ(menu->numberOfItems(), static_cast<size_t>(2));

    // tag / title による検索
    first->setTag(10);
    TS_CHECK(menu->itemWithTag(10) == first);
    TS_CHECK(menu->itemWithTag(999) == nullptr);
    TS_CHECK(menu->itemWithTitle("Quit") == quit);
    TS_CHECK(menu->itemWithTitle("quit") == nullptr);  // 完全一致のみ

    // itemWithTag はサブメニューの中も再帰的に探す
    const ty::Ptr<ty::Menu> submenu = ty::make<ty::Menu>("Sub");
    const ty::Ptr<ty::MenuItem> nestedItem = ty::make<ty::MenuItem>("Nested");
    nestedItem->setTag(42);
    submenu->addItem(nestedItem);
    const ty::Ptr<ty::MenuItem> submenuItem = ty::make<ty::MenuItem>("SubItem");
    submenuItem->setSubmenu(submenu);
    menu->addItem(submenuItem);
    TS_CHECK(menu->itemWithTag(42) == nestedItem);
    // itemWithTitle は直下のみ（サブメニューは探索しない）
    TS_CHECK(menu->itemWithTitle("Nested") == nullptr);

    // サブメニューのタイトル継承（nib の代わりにコードで組むための補助）
    const ty::Ptr<ty::Menu> inheritSubmenu = ty::make<ty::Menu>("");
    const ty::Ptr<ty::MenuItem> inheritItem = ty::make<ty::MenuItem>("View");
    inheritItem->setSubmenu(inheritSubmenu);
    TS_CHECK_EQ(inheritSubmenu->title(), std::string("View"));

    // performAction は enabled のときだけ実行する
    int clickCount = 0;
    ty::MenuItem item("Do", [&clickCount] { ++clickCount; });
    TS_CHECK(item.hasAction());
    item.performAction();
    TS_CHECK_EQ(clickCount, 1);
    item.setEnabled(false);
    TS_CHECK(!item.isEnabled());
    item.performAction();
    TS_CHECK_EQ(clickCount, 1);
    item.setEnabled(true);
    item.performAction();
    TS_CHECK_EQ(clickCount, 2);

    // state / keyEquivalent / 空項目（nullptr は空項目に置換される）
    item.setState(1);
    TS_CHECK_EQ(item.state(), 1);
    item.setKeyEquivalent("k");
    TS_CHECK_EQ(item.keyEquivalent(), std::string("k"));
    TS_CHECK_EQ(item.className(), std::string("MenuItem"));
    menu->addItem(ty::Ptr<ty::MenuItem>());
    TS_CHECK_EQ(menu->numberOfItems(), static_cast<size_t>(4));
    TS_CHECK(menu->itemAtIndex(3) != nullptr);
    menu->removeAllItems();
    TS_CHECK_EQ(menu->numberOfItems(), static_cast<size_t>(0));
    menu->update();
    TS_CHECK_EQ(menu->className(), std::string("Menu"));
}

// -----------------------------------------------------------------------------
// Controls（NSControl 系 + NSTableView + NSBezierPath）
// -----------------------------------------------------------------------------
void testControls() {
    // Control の値・状態・タグ
    ty::Control control(ty::makeRect(0.0, 0.0, 10.0, 10.0));
    TS_CHECK_EQ(control.className(), std::string("Control"));
    control.setIntValue(5);
    control.setFloatValue(1.5);
    control.setStringValue("text");
    control.setState(1);
    control.setTag(7);
    control.setSelectedTag(3);
    TS_CHECK_EQ(control.intValue(), 5);
    TS_CHECK_EQ(control.floatValue(), 1.5);
    TS_CHECK_EQ(control.stringValue(), std::string("text"));
    TS_CHECK_EQ(control.state(), 1);
    TS_CHECK_EQ(control.tag(), 7);
    TS_CHECK_EQ(control.selectedTag(), 3);
    TS_CHECK(control.isEnabled());

    // performClick は enabled のときだけ action を呼ぶ
    int clicks = 0;
    control.setAction([&clicks] { ++clicks; });
    control.performClick();
    TS_CHECK_EQ(clicks, 1);
    control.setEnabled(false);
    control.performClick();
    TS_CHECK_EQ(clicks, 1);
    control.setEnabled(true);
    control.setTarget([&clicks] { ++clicks; });
    TS_CHECK(static_cast<bool>(control.target()));
    control.performClick();
    TS_CHECK_EQ(clicks, 2);

    // Button / TextField / Slider / Stepper / ImageView
    ty::Button button(ty::makeRect(0.0, 0.0, 20.0, 10.0));
    button.setTitle("OK");
    TS_CHECK_EQ(button.title(), std::string("OK"));
    TS_CHECK_EQ(button.className(), std::string("Button"));

    ty::TextField field;
    TS_CHECK(field.isEditable());
    TS_CHECK(field.isSelectable());
    field.setEditable(false);
    field.setSelectable(false);
    TS_CHECK(!field.isEditable());
    TS_CHECK(!field.isSelectable());
    TS_CHECK_EQ(field.className(), std::string("TextField"));

    ty::Slider slider;
    TS_CHECK_EQ(slider.minValue(), 0.0);
    TS_CHECK_EQ(slider.maxValue(), 1.0);
    slider.setMinValue(-5.0);
    slider.setMaxValue(10.0);
    TS_CHECK_EQ(slider.minValue(), -5.0);
    TS_CHECK_EQ(slider.maxValue(), 10.0);

    ty::Stepper stepper;
    TS_CHECK_EQ(stepper.className(), std::string("Stepper"));

    ty::ImageView imageView;
    TS_CHECK(imageView.image() == nullptr);
    const ty::Ptr<ty::Image> image = ty::Image::imageWithSize(2, 2);
    imageView.setImage(image);
    TS_CHECK(imageView.image() == image);

    // TableView: selectRow は範囲へ丸め、選択が変わったときだけ通知する
    ty::TableView table(ty::makeRect(0.0, 0.0, 100.0, 100.0));
    table.setDataSource([] { return 3; }, [](int column) {
        (void)column;
        std::vector<std::string> rows;
        rows.push_back("a");
        return rows;
    });
    TS_CHECK_EQ(table.numberOfRows(), 3);
    TS_CHECK_EQ(table.selectedRow(), -1);

    std::vector<int> notified;
    table.setSelectHandler([&notified](int row) { notified.push_back(row); });
    table.selectRow(99);  // 2 に丸められる
    TS_CHECK_EQ(table.selectedRow(), 2);
    TS_CHECK_EQ(notified.size(), static_cast<size_t>(1));
    table.selectRow(2);  // 変化なし → 通知しない
    TS_CHECK_EQ(notified.size(), static_cast<size_t>(1));
    table.selectRow(-5);  // -1（選択なし）に丸められる
    TS_CHECK_EQ(table.selectedRow(), -1);
    TS_CHECK_EQ(notified.size(), static_cast<size_t>(2));
    if (notified.size() == 2) {
        TS_CHECK_EQ(notified[0], 2);
        TS_CHECK_EQ(notified[1], -1);
    }
    table.reloadData();
    TS_CHECK(table.needsDisplay());

    // BezierPath（矩形・線のみ）
    const ty::BezierPath path =
        ty::BezierPath::bezierPathWithRect(ty::makeRect(0.0, 0.0, 4.0, 4.0));
    TS_CHECK_EQ(path.points().size(), static_cast<size_t>(4));
    // 4 隅を (minX,minY) → (maxX,minY) → (maxX,maxY) → (minX,maxY) の順に持つ
    TS_CHECK_EQ(path.points()[0].x, 0.0);
    TS_CHECK_EQ(path.points()[0].y, 0.0);
    TS_CHECK_EQ(path.points()[1].x, 4.0);
    TS_CHECK_EQ(path.points()[1].y, 0.0);
    TS_CHECK_EQ(path.points()[2].x, 4.0);
    TS_CHECK_EQ(path.points()[2].y, 4.0);
    TS_CHECK_EQ(path.points()[3].y, 4.0);
    const ty::Rect bounds = path.bounds();
    TS_CHECK_EQ(bounds.origin.x, 0.0);
    TS_CHECK_EQ(bounds.origin.y, 0.0);
    TS_CHECK_EQ(bounds.size.width, 4.0);
    TS_CHECK_EQ(bounds.size.height, 4.0);
    // 点が無ければゼロ矩形
    const ty::BezierPath emptyPath;
    TS_CHECK_EQ(emptyPath.bounds().size.width, 0.0);

    // BezierPath の描画は現在の描画先へ
    const ty::Ptr<ty::Image> canvas = ty::Image::imageWithSize(8, 8);
    ty::BezierPath stroked = ty::BezierPath::bezierPathWithRect(ty::makeRect(0.0, 0.0, 4.0, 4.0));
    stroked.setColor(ty::Color::blueColor());
    stroked.setLineWidth(1.0);
    canvas->lockFocus();
    stroked.stroke();
    canvas->unlockFocus();
    TS_CHECK(canvas->bitmap()->colorAt(0, 0) == ty::Color::blueColor());
    TS_CHECK_EQ(canvas->bitmap()->colorAt(1, 1).alpha255(), 0);

    ty::BezierPath filled = ty::BezierPath::bezierPathWithRect(ty::makeRect(0.0, 0.0, 4.0, 4.0));
    filled.setColor(ty::Color::greenColor());
    canvas->lockFocus();
    filled.fill();
    canvas->unlockFocus();
    TS_CHECK(canvas->bitmap()->colorAt(1, 1) == ty::Color::greenColor());
}

// -----------------------------------------------------------------------------
// Dialog（NSOpenPanel / NSRunAlertPanel 相当）
// -----------------------------------------------------------------------------
void testDialog() {
    // 環境変数を退避しておく（テスト後に戻す）
    const char* savedEnvironment = std::getenv("TY_FILEPANEL_AUTO_PATH");
    const std::string savedEnvironmentValue =
        savedEnvironment != nullptr ? std::string(savedEnvironment) : std::string();
    setEnvironmentVariable("TY_FILEPANEL_AUTO_PATH", "");

    // 既定はキャンセル（無頭ではユーザー操作が無い）
    ty::FilePanel panel;
    panel.setTitle("Open");
    panel.setCanChooseFiles(true);
    TS_CHECK_EQ(panel.title(), std::string("Open"));
    TS_CHECK_EQ(panel.runModal(), ty::NSCancelButton);
    TS_CHECK_EQ(panel.filename(), std::string());
    TS_CHECK_EQ(panel.runModal(), 0);

    // 自動応答（テスト用）
    panel.setAutoResponse(true, "C:/data/file.txt");
    TS_CHECK_EQ(panel.runModal(), ty::NSOKButton);
    TS_CHECK_EQ(panel.filename(), std::string("C:/data/file.txt"));
    TS_CHECK_EQ(panel.filenames().size(), static_cast<size_t>(1));
    panel.setAutoResponse(false, "C:/data/file.txt");
    TS_CHECK_EQ(panel.runModal(), ty::NSCancelButton);
    TS_CHECK_EQ(panel.filename(), std::string());

    // 環境変数 TY_FILEPANEL_AUTO_PATH（プロセスを再起動せずに応答を差し替える）
    ty::FilePanel envPanel;
    TS_CHECK(setEnvironmentVariable("TY_FILEPANEL_AUTO_PATH", "C:/auto/chosen.bmp"));
    TS_CHECK_EQ(envPanel.runModal(), ty::NSOKButton);
    TS_CHECK_EQ(envPanel.filename(), std::string("C:/auto/chosen.bmp"));
    TS_CHECK(setEnvironmentVariable("TY_FILEPANEL_AUTO_PATH", ""));
    TS_CHECK_EQ(envPanel.runModal(), ty::NSCancelButton);
    TS_CHECK_EQ(envPanel.filename(), std::string());
    setEnvironmentVariable("TY_FILEPANEL_AUTO_PATH", savedEnvironmentValue.c_str());

    // アラートパネル（既定は NSAlertDefaultReturn）
    TS_CHECK_EQ(ty::runAlertPanel("t", "m"), ty::NSAlertDefaultReturn);
    TS_CHECK_EQ(ty::runInformationalAlertPanel("t", "m"), ty::NSAlertDefaultReturn);
    TS_CHECK_EQ(ty::runCriticalAlertPanel("t", "m"), ty::NSAlertDefaultReturn);
    TS_CHECK_EQ(ty::runAlertPanel("t", "m", "OK", "Cancel"), ty::NSAlertDefaultReturn);

    // 応答の固定と解除
    ty::setAutoAlertResponse(ty::NSAlertOtherReturn);
    TS_CHECK_EQ(ty::runAlertPanel("t", "m"), ty::NSAlertOtherReturn);
    TS_CHECK_EQ(ty::runInformationalAlertPanel("t", "m"), ty::NSAlertOtherReturn);
    TS_CHECK_EQ(ty::runCriticalAlertPanel("t", "m"), ty::NSAlertOtherReturn);
    ty::clearAutoAlertResponses();
    TS_CHECK_EQ(ty::runAlertPanel("t", "m"), ty::NSAlertDefaultReturn);
    TS_CHECK_EQ(ty::NSAlertDefaultReturn, ty::NSOKButton);
    TS_CHECK_EQ(ty::NSCancelButton, 0);

    // モーダル関連は無頭では記録のみ（例外を投げない）
    ty::stopModalWithCode(ty::NSOKButton);
    ty::abortModal();
    TS_CHECK_EQ(panel.className(), std::string("FilePanel"));
}

// -----------------------------------------------------------------------------
// Audio / Movie（無頭プレイヤー）
// -----------------------------------------------------------------------------
void testAudio() {
    const ty::Ptr<ty::AudioPlayer> player = ty::makeNullAudioPlayer();
    TS_CHECK(player != nullptr);
    TS_CHECK_EQ(player->className(), std::string("NullAudioPlayer"));
    TS_CHECK(!player->isPlaying());
    TS_CHECK_EQ(player->volume(), 1.0f);
    TS_CHECK_EQ(player->duration(), 0.0);

    // 空パスは再生できない（原 -play が NO を返すケース）
    TS_CHECK(!player->playFile("", false, 1.0f));
    TS_CHECK(!player->isPlaying());

    int finished = 0;
    player->setFinishHandler([&finished] { ++finished; });

    TS_CHECK(player->playFile("sound.wav", true, 0.5f));
    TS_CHECK(player->isPlaying());
    TS_CHECK(player->loop());
    TS_CHECK_NEAR(static_cast<double>(player->volume()), 0.5, 1e-6);

    // pause / resume は無頭では再生フラグを変えない
    player->pause();
    TS_CHECK(player->isPlaying());
    player->resume();
    TS_CHECK(player->isPlaying());

    // stop は完了ハンドラを 1 回だけ呼ぶ（同一再生に対して二重通知しない）
    player->stop();
    TS_CHECK(!player->isPlaying());
    TS_CHECK_EQ(finished, 1);
    player->stop();
    TS_CHECK_EQ(finished, 1);

    // もう一度 play すると再び通知できる
    TS_CHECK(player->playData(ty::Data::withBytes("wav", 3), false, 0.8f));
    TS_CHECK(player->isPlaying());
    player->stop();
    TS_CHECK_EQ(finished, 2);

    // 空データは再生不可
    TS_CHECK(!player->playData(ty::Data(), false, 1.0f));
    player->setVolume(0.25f);
    TS_CHECK_NEAR(static_cast<double>(player->volume()), 0.25, 1e-6);
}

void testMovie() {
    const ty::Ptr<ty::MoviePlayer> player = ty::makeNullMoviePlayer();
    TS_CHECK(player != nullptr);
    TS_CHECK_EQ(player->className(), std::string("NullMoviePlayer"));
    TS_CHECK(!player->open(""));  // 空パスは開けない
    TS_CHECK(!player->isPlaying());

    int finished = 0;
    player->setFinishHandler([&finished] { ++finished; });

    // 再生していない状態の stop は完了通知を出さない
    player->stop();
    TS_CHECK_EQ(finished, 0);
    TS_CHECK(!player->isFinished());

    TS_CHECK(player->open("movie.mov"));
    TS_CHECK_EQ(player->moviePath(), std::string("movie.mov"));
    TS_CHECK(!player->isPlaying());

    player->play();
    TS_CHECK(player->isPlaying());
    TS_CHECK(!player->isFinished());
    TS_CHECK_NEAR(player->currentTime(), 0.0, 1e-12);

    // 再生中の stop は終了扱いにして完了ハンドラを 1 回だけ呼ぶ
    player->stop();
    TS_CHECK(!player->isPlaying());
    TS_CHECK(player->isFinished());
    TS_CHECK_EQ(finished, 1);
    player->stop();
    TS_CHECK_EQ(finished, 1);

    // gotoBeginning は位置を戻し終了フラグを下ろす（再生状態は変えない）
    player->gotoBeginning();
    TS_CHECK_NEAR(player->currentTime(), 0.0, 1e-12);
    TS_CHECK(!player->isFinished());
    TS_CHECK(!player->isPlaying());

    // もう一度 play すると再び通知できる
    player->play();
    player->stop();
    TS_CHECK_EQ(finished, 2);

    // 音量とループモード
    player->setVolume(0.5f);
    TS_CHECK_NEAR(static_cast<double>(player->volume()), 0.5, 1e-6);
    player->setLoopMode(ty::MovieLoopMode::LoopingPlayback);
    TS_CHECK(player->loopMode() == ty::MovieLoopMode::LoopingPlayback);
    TS_CHECK_EQ(player->duration(), 0.0);
    TS_CHECK_EQ(player->movieSize().width, 0.0);
}

}  // namespace

int main() {
    ts::setFile("platform_headless_test.cpp");

    TS_RUN(testApplication);
    TS_RUN(testPlatformServices);
    TS_RUN(testWindow);
    TS_RUN(testView);
    TS_RUN(testMenu);
    TS_RUN(testControls);
    TS_RUN(testDialog);
    TS_RUN(testAudio);
    TS_RUN(testMovie);

    return ts::finish();
}

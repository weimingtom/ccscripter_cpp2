# CCScripter Objective-C → C++ 移植指南（契约文档）

> **原ファイルの文字コード**：CCScripter_objc/source/ のファイルは Shift_JIS(CP932) です。ead ツール等で直接開けない場合は、$py -c "import io,glob;[io.open(f,'w',encoding='utf-8').write(io.open(f,encoding='cp932',errors='replace').read()) for f in []]" のような変換を行うか、Python の cp932 コーデックで読んでください。


本文件是本次移植的**唯一规范**。所有参与移植的代码必须严格遵守本文件的约定，
以保证 200 余个独立移植的单元能拼装成一个可编译、可维护的整体。

原项目：`CCScripter_objc/`（Tukuyomi / CCScripter，NScripter 引擎的 Mac OS X 实现，
BSD 许可，作者 toveta）。目标：`cpp/` 下**可移植 C++17**实现。

---

## 1. 目标与范围

| 项 | 决定 |
| --- | --- |
| 语言 | C++17（`-std=c++17`，无编译器扩展） |
| 平台 | 跨平台。不依赖 Cocoa / AppKit / QuickTime |
| 运行时依赖 | 仅 C++ 标准库（可选 `-lz` 用于 PNG 解码，默认关闭） |
| 结构 | **一类一文件，保留原类名、方法名、字段语义、控制流** |
| 编译单元 | 每个原 `.m` 对应一个 `.cpp`；每个原 `.h` 对应一个 `.h` |
| 命名空间 | 全部置于 `namespace ty`，避免与宿主程序冲突 |
| 图形/音频/窗口 | 经 `ty::platform` 抽象；仓库内提供 **headless（无头）后端** |
| 单元测试 | `cpp/tests/` 下提供 smoke test，`ctest` 可跑 |

移植原则（按优先级）：

1. **行为等价**：脚本语义、文件格式解析、状态机转换必须与原实现一致。
2. **结构等价**：类名、方法名、成员变量、注释（日语注释保留）对应可查。
3. **可编译**：全树必须通过 `build.ps1` / `cmake` 构建，无警告级错误。
4. **可读**：用现代 C++ 表达原 ObjC 意图，不做"字符串替换式"生硬翻译。

**不移植**：`.nib` 资源（改为代码构建 UI 模型 + 平台后端）、`.pbproj`（改用 CMake）、
二进制 `.app`/`.bundle` 产物、CVS 元数据。

---

## 2. 目录与文件映射

```
cpp/
  CMakeLists.txt              构建入口
  build.ps1 / build.sh        便捷构建脚本（Windows / POSIX）
  README.md                   构建、运行、移植状态说明
  docs/PORTING_GUIDE.md       本文件
  docs/STATUS.md              逐文件移植状态矩阵
  include/ty/
    Foundation.h              伞头文件：一次包含 Foundation + platform 全部内容
    foundation/*.h            Foundation 子集（值类型、容器、图像、编码…）
    platform/*.h              平台抽象（窗口、视图、音频、影片、对话框…）
    TY*.h                     移植后的类头文件（与原 source/*.h 一一对应）
  src/
    foundation/*.cpp
    platform/headless/*.cpp   无头后端实现
    TY*.cpp
    parser/                   语法分析器子系统
    tools/                    FLogMarge / GlovalMarge / WaveBooster / Wave2Aiff
  tests/*.cpp
```

映射规则：

| 原文件 | 目标文件 |
| --- | --- |
| `source/Foo.h` | `include/ty/Foo.h` |
| `source/Foo.m` | `src/Foo.cpp` |
| `source/Parser/Foo.h` | `include/ty/Foo.h`（扁平放置，包含路径统一） |
| `source/Parser/Foo.m` | `src/parser/Foo.cpp` |
| `source/Parser/NScrParser.y` `.l` | `src/parser/NScrParser.cpp` + `NscrLexer.cpp`（手写递归下降，保持同样的规约/优先级） |
| `source/FLogMarge_Main.m` 等 | `src/tools/FLogMarge_Main.cpp` 等 |
| `source/lzss.h` `lzss.m` | `include/ty/lzss.h` `src/lzss.cpp`（保持 C 风格 API，`extern "C"` 不必要） |
| `source/spb.h/.m` | `include/ty/spb.h` `src/spb.cpp` |

所有 `#include` 使用 `ty/` 前缀（编译加 `-Icpp/include`）：

```cpp
#include "ty/Foundation.h"        // 原 #import <Cocoa/Cocoa.h> / <Foundation/Foundation.h>
#include "TYResourceServer.h"  // 原 #import "TYResourceServer.h"
```

禁止相对路径包含、禁止 `../`。

---

## 3. 命名与签名

| ObjC | C++ |
| --- | --- |
| `@interface TYFoo : NSObject` | `class TYFoo : public Object`（或 `: public Image` 等对应基类） |
| `@interface TYFoo` 继承自自定义类 | 同样继承对应 C++ 类 |
| `-(void)drawRect:(NSRect)r` | `void drawRect(Rect r)` |
| `-(void)setImage:(NSImage*)i inRect:(NSRect)r` | `void setImage(Image* i, Rect r)` |
| `+(id)sharedManager` | `static TYStageManager* sharedManager()` |
| `+(id)archiverWithContentsOfFile:(NSString*)p` | `static Ptr<TYArchiver> archiverWithContentsOfFile(const std::string& p)` |
| `-(id)initWithContentsOfFile:(NSString*)p` | 构造函数 `explicit TYFileLog(const std::string& p)`；需要"失败返回 nil"语义时用静态工厂返回 `Ptr<T>`（空即失败） |
| `@protocol TYController` | `class TYController { public: virtual ~TYController() = default; ... };` |
| `id` 成员（任意对象） | 具体类型指针；确实多态处用 `Object*` |
| `SEL` | 见 §6.6（改为 `std::function` / 枚举分派，不保留字符串选择器） |
| `BOOL` | `bool`（`YES`/`NO` → `true`/`false`） |
| `IBOutlet` | 普通成员（由代码构建 UI 模型时赋值） |
| `enum { A, B }` | `enum class` 或保留 `enum`；常量名保持不变 |

**方法名**：取 ObjC selector 的第一段（含 `set`/`get` 前缀语义），后续标签舍弃；
仅当同一类存在**同名同参数个数**冲突时才追加标签（例如 `fooFromRect`）。
`init...` → 构造函数或 `static Ptr<T> create...(…)`。
`description` → `std::string description() const`。

**变量名**：成员变量保留原名（`bgImage`, `tpStatus`…）；去掉下划线后缀风格转换，
统一为 `camelCase` 成员 + 无前缀（原代码用 `bgImage`，保持）。

**枚举**：保持原名与原值（`TYNoSkip`, `TYOnetimeSkipMask`…），可放 `enum`。

**常量/宏**：`#define` 的对象常量改为 `inline const` / `inline constexpr`
（`constexpr char kDefaultNsaArchive[] = "arc%s.nsa";` 或保留宏，二者皆可，**同一文件内统一**）。
`extern NSString* const TYFoo;` → `extern const std::string TYFoo;`（定义在对应 `.cpp`）。

---

## 4. 类型映射表（Foundation 子集）

| Cocoa | 移植后 | 头文件 |
| --- | --- | --- |
| `NSString*` / `NSMutableString*` | `std::string`（UTF-8 字节串，值语义） | `<string>` |
| `NSArray*` / `NSMutableArray*` | `Array`（共享数据、拷贝即别名，与原语义一致） | `ty/foundation/Array.h` |
| `NSDictionary*` / `NSMutableDictionary*` | `Dictionary`（同上） | `ty/foundation/Dictionary.h` |
| `NSSet*` / `NSMutableSet*` | `Set` | `ty/foundation/Set.h` |
| `NSNumber*` | `Value`（`Value(3)`, `Value(1.5)`, `Value(true)`） | `ty/foundation/Value.h` |
| `NSNull*` | `Value()`（空值，`isNone()`） | 同上 |
| `NSValue`（point/size/rect） | `Value::fromPoint/fromSize/fromRect` | 同上 |
| `NSData*` / `NSMutableData*` | `Data` | `ty/foundation/Data.h` |
| `NSImage*` | `Image`（裸指针 `Image*` 用于非拥有引用，`Ptr<Image>` 用于拥有） | `ty/foundation/Image.h` |
| `NSBitmapImageRep*` | `Bitmap` | 同上 |
| `NSColor*` | `Color` | `ty/foundation/Color.h` |
| `NSFont*` | `Font` | `ty/foundation/Font.h` |
| `NSRect` / `NSPoint` / `NSSize` | `Rect` / `Point` / `Size` | `ty/foundation/Geometry.h` |
| `NSRange` | `Range`（`location`, `length`） | `ty/foundation/Range.h` |
| `NSDate*` / `NSCalendarDate*` | `Date` | `ty/foundation/Date.h` |
| `NSFileHandle*` | `FileHandle` | `ty/foundation/FileHandle.h` |
| `NSFileManager` | `namespace file` 自由函数 | `ty/foundation/FileManager.h` |
| `NSScanner*` | `Scanner` | `ty/foundation/Scanner.h` |
| `NSCharacterSet*` | `CharacterSet` | `ty/foundation/CharacterSet.h` |
| `NSException` / `raise:format:` | `Exception` / `ty::raise()` | `ty/foundation/Exception.h` |
| `NSLog`, `NSLog2` | `ty::logf()` / `ty::log()` | `ty/foundation/Log.h` |
| `NSNotification*` | `Notification` | `ty/foundation/Notification.h` |
| `NSNotificationCenter` | `NotificationCenter` | 同上 |
| `NSTimer`, `performSelector:...afterDelay:` | `Scheduler` / `ty::performLater()` | `ty/foundation/Scheduler.h` |
| `NSRunLoop`, `NSThread` | `ty::runLoop()`, `ty::detachThread()` | `ty/foundation/Scheduler.h` |
| `NSCoder` | `Coder` | `ty/foundation/Coder.h` |
| `NSAttributedString`, `NSTextStorage`, `NSTextContainer`, `NSLayoutManager` | `AttributedString`, `TextStorage`, `TextContainer`, `LayoutManager` | `ty/foundation/TextLayout.h` |
| `NSView`, `NSWindow`, `NSMenu`, `NSMenuItem`, `NSEvent`, `NSCursor` | `platform::View`, `Window`, `Menu`, `MenuItem`, `Event`, `Cursor` | `ty/platform/*.h` |
| `NSApplication`, `NSApp` | `Application` | `ty/platform/Application.h` |
| `NSSound`, `NSMovie`, `NSMovieView`, `QuickTime` | `AudioPlayer`, `MoviePlayer` 接口 | `ty/platform/Audio.h`, `Movie.h` |
| `NSOpenPanel`, `NSSavePanel`, `NSRunAlertPanel` | `FilePanel`, `ty::runAlertPanel()` | `ty/platform/Dialog.h` |

### 4.1 字符串

`std::string` 是 UTF-8。原文里 `[str length]`、`characterAtIndex:`、`substringWithRange:`
都是 **按字符** 的，必须改用字符工具函数（不要用 `std::string::length()`，它按字节）：

```cpp
charCount(str)              // [str length]
charAtIndex(str, i)         // [str characterAtIndex:i]   -> char32_t
charsInRange(str, r)        // [str substringWithRange:r]（r 为字符索引）
substringFromIndex(str, i)  // [str substringFromIndex:i]
substringToIndex(str, i)    // [str substringToIndex:i]
substringSJISRange(...)     // 原 TY-NSStringAddition 的按 SJIS 字节切分，移植后按字符
```

其它字符串工具（`ty/foundation/StringUtil.h`）：
`stringByAppendingString`, `stringByAppendingPathComponent`, `lastPathComponent`,
`pathExtension`, `stringByDeletingPathExtension`, `componentsSeparatedByString`,
`componentsSeparatedByStringAndTrim`, `stringByReplacingOccurrencesOfString`,
`hasPrefix`, `hasSuffix`, `lowercase`, `uppercase`, `trimmed`,
`compareTo`（返回 `ComparisonResult`）、`stringWithFormat` 见 §6.2。

### 4.2 值语义与共享语义

- `std::string`、`Value`、`Data`、`Array`、`Dictionary`、`Set`：**赋值即共享底层数据**
  （`Array`/`Dictionary`/`Set`/`Data` 内部为 `std::shared_ptr<容器>`，拷贝 = 别名），
  这精确对应 ObjC 中对象指针赋值。**原代码里 `[arr addObject:]` 后传出去的数组能看到变化**，
  用这套类型即可保持行为。
- `Image` / `Bitmap` / 自定义类对象：通过 `Ptr<T>`（`std::shared_ptr`）表达被拥有引用，
  `T*` 表达非拥有引用（成员互相引用、参数）。
- **禁止**用 `unique_ptr` 传递所有权给需要共享的对象，禁止在成员间形成 `shared_ptr` 环。

### 4.3 `Value` 常用操作

```cpp
Value v = argments.objectAtIndex(0);
v.intValue()        // [v intValue]（字符串会按数字前缀解析，同 NSString）
v.floatValue()      // double
v.boolValue()
v.stringValue()     // 数字会转成文本（同 NSNumber -stringValue）
v.isNone()          // NSNull / nil 判定
v.isString() / v.isInt() / v.isFloat() / v.isArray() / v.isDict() / v.isData() / v.isObject()
v.arrayValue() / v.dictValue() / v.dataValue() / v.objectValue()
v.compare(other)    // -> ComparisonResult
```

`NSNumber` 的 `numberWithInt:` → `Value(3)`；`numberWithBool:` → `Value(true)`；
`numberWithFloat:` → `Value(1.5f)`。避免在容器里混用不同类型。

---

## 5. 内存与所有权

原代码大量 `retain`/`release`/`autorelease`。移植规则：

| 原写法 | 移植写法 |
| --- | --- |
| `[[Foo alloc] init...]` 后 `autorelease` | `std::make_shared<Foo>(...)` 或局部值 |
| 成员 `x = [[Foo alloc] init]`，`dealloc` 里 `release` | 成员 `Ptr<Foo> x;` 直接赋值 |
| `[obj retain]` | 一般删除；若对象由外部拥有，用 `Ptr<T>` 拷贝（共享） |
| `[super dealloc]` | 删除（析构函数自动处理） |
| `nil` 消息安全（`[nil foo]` 无效果） | **必须显式判空**：`if (obj) obj->foo();` |
| `NSAutoreleasePool` | 删除（或用 `Scope`/RAII，无需手工池） |

`nil` 消息语义是移植中最容易出错的地方：原代码常写 `[ maybeNil doSomething ]`，
移植后必须是 `if (maybeNil) maybeNil->doSomething();`。

单例：`+(id)sharedEngine` → `static TYScriptEngine* TYScriptEngine::sharedEngine()`
（内部 `static TYScriptEngine instance;` 或 `static Ptr<T> s;`）。

---

## 6. 常用翻译模式（对照表）

### 6.1 消息发送

```objc
[obj doThing];                       obj->doThing();
[obj doThing:x];                     obj->doThing(x);
[obj setValue:1 forKey:@"k"];        obj->setValue(Value(1), "k");
[[Foo alloc] initWithSize:s];        std::make_shared<Foo>(s)
[Foo sharedObject];                  Foo::sharedObject()
```

### 6.2 格式化字符串

ObjC 的 `%@` / `stringWithFormat:` 改为 `ty::str(...)`（可变参数拼接，支持
`std::string`, `const char*`, 整数, 浮点, `Value`, `Point/Size/Rect`）：

```objc
[NSString stringWithFormat:@"ty_%@:", cmd]      ty::str("ty_", cmd, ":")
[NSString stringWithFormat:@"%d/%d", a, b]      ty::str(a, "/", b)
```

需要 printf 风格时用 `ty::format("...%d", n)`。

### 6.3 容器

```objc
NSMutableArray *a = [NSMutableArray array];
[a addObject:x];                     Array a; a.addObject(x);
[a objectAtIndex:i]                  a.objectAtIndex(i)
[a count]                            a.count()
[arr componentsJoinedByString:@","]  arr.componentsJoinedByString(",")
[NSString stringWithFormat:...] 路径拼接 → stringByAppendingPathComponent(path, name)
for (id o in arr) { ... }            for (const Value& o : arr) { ... }
[dict objectForKey:k]                dict.objectForKey(k)     // 不存在返回空 Value
[dict setObject:v forKey:k]          dict.setObjectForKey(v, k)
[dictionaryWithObjectsAndKeys: ...]  Dictionary{{k1, v1}, {k2, v2}}（初始化列表，按序成对）
```

### 6.4 图像绘制（保持 Cocoa 语义）

原代码依靠 `lockFocus`/`unlockFocus` 的"当前绘图目标"语义与
`compositeToPoint:`（把**自己**画进当前目标）语义。移植后语义完全一致：

```objc
[img lockFocus];                     img->lockFocus();
[[NSColor blackColor] set];          setCurrentColor(Color::blackColor());
NSRectFill(r);                       fillRect(r);
[src compositeToPoint:p fromRect:r]; src->compositeToPointFromRect(p, r, CompositingOperation::Copy);
[img unlockFocus];                   img->unlockFocus();
```

`Image::compositeToPoint*` / `drawInRect` 把**自身**绘制到当前目标
（`GraphicsState::target()`），与 Cocoa 相同。若当前无目标，则画到平台后备缓冲。

### 6.5 `performSelector:withObject:afterDelay:`

```objc
[self performSelector:@selector(nextFrame) withObject:nil afterDelay:0.05];
[NSObject cancelPreviousPerformRequestsWithTarget:self];
```

```cpp
performLater(this, 0.05, [this] { nextFrame(); });
cancelPerformRequests(this);
```

`performSelector:withObject:` **同步**调用且参数为对象时，直接写成普通调用 + 闭包捕获。

### 6.6 动态选择器分派（`ty_*` 命令、keyBind）

原引擎用 `NSSelectorFromString(@"ty_...")` + `respondsToSelector:` + `performSelector:`
分派脚本命令。C++ 改为**命令表**：

```cpp
// 基类：ty/foundation/CommandReceiver.h
class CommandReceiver {
public:
    virtual ~CommandReceiver() = default;
    bool respondsToCommand(const std::string& name) const;
    bool performCommand(const std::string& name, Array& argments);
protected:
    void registerCommand(const char* name, std::function<void(Array&)> fn);
private:
    std::unordered_map<std::string, std::function<void(Array&)>> commands_;
};
```

每个类在构造时用 `registerCommand("bg", [this](Array& a){ ty_bg(a); });` 注册。
命令名 = 原 selector 去掉 `ty_` 与末尾 `:`，全小写。
`TYScriptEngine::eval` 的分派顺序保持不变：自身 → stageManager → controller。

`TYKeyBind` 的 keycode→selector 映射改为 keycode→`KeyAction` 枚举，由
`TYMainController` 用 `switch` 分派。

### 6.7 通知

```objc
[[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(didChange:)
                                             name:TYFooNotification object:nil];
[[NSNotificationCenter defaultCenter] postNotificationName:N object:obj];
```

```cpp
NotificationCenter::defaultCenter().addObserver(this, TYFooNotification,
    [this](Notification* n) { didChange(n); });
NotificationCenter::defaultCenter().postNotificationName(N, obj);
```

`removeObserver:` → `NotificationCenter::defaultCenter().removeObserver(this);`（析构函数中调用）。

### 6.8 序列化（存档）

`NSCoding` / `NSArchiver` / `NSUnarchiver` 改为 `Coder`（键值式，底层为 `Dictionary`，
落盘为属性列表/二进制）：

```objc
- (void)encodeWithCoder:(NSCoder*)c { [c encodeObject:bgPath]; [c encodePoint:p]; }
- (id)initWithCoder:(NSCoder*)c { bgPath = [c decodeObject]; ... }
```

```cpp
void encodeWithCoder(Coder& coder) const override;   // coder.encodeObject(bgPath, "bgPath")
bool decodeWithCoder(Coder& coder) override;         // bgPath = coder.decodeObject("bgPath")
```

`TYSaveDataCoding` 协议的方法 `encodeWithSaveData` / `decodeWithSaveData:` 保留原名
（`encodeWithSaveData()` / `decodeWithSaveData(Object*)`）。

> **注意**：存档文件格式与原 Mac 版 `.msav`（NSArchiver 归档）**不兼容**，
> 新格式为可移植的属性列表。这是已知且有意为之的差异，记录在 `docs/STATUS.md`。

### 6.9 异常与断言

```objc
[NSException raise:@"TYNotImpelementException" format:@"not implement"];
NSAssert(cond, @"msg"); NSBeep();
```

```cpp
ty::raise("TYNotImpelementException", "not implement");
TY_ASSERT(cond, "msg"); ty::beep();
```

### 6.10 日志

`NSLog(@"x=%d", n)` → `ty::logf("x=%d", n)`。
`NSLog2/NSLog3`（项目内自定义）→ `ty::logf`。文件日志 `TYFileLog` 保持原类。

---

## 7. 平台抽象（GUI / 音频 / 影片 / 对话框）

Mac 专属 API 的移植策略：

| 原功能 | 移植策略 |
| --- | --- |
| 窗口/视图/事件 | 保留 `View`/`Window` 类与事件回调逻辑（可测、可移植）；绘制走 `Image` |
| `Nib` 界面（菜单、对话框、面板） | 用代码构造 `Menu`/`MenuItem`/`Control` 模型；外观由后端实现 |
| `NSImage`/`NSBitmapImageRep` | 自带 `Image`/`Bitmap`（RGBA8），像素级操作完全移植 |
| 图像文件解码（BMP/PNG/JPEG） | `ImageCodec` 接口；内置 BMP 解码器（NScripter 主格式），PNG 经可选 zlib，JPEG 留接口 |
| 声音（NSSound / QuickTime / libsndfile / Ogg） | `AudioPlayer` 接口 + 无头实现；解码器（Wave2Aiff、Wave、OggVorbis、libsndfile）**保持原移植代码** |
| 影片（QuickTime NSMovie） | `MoviePlayer` 接口 + 无头实现；控制逻辑保留 |
| 剪贴板/光标/全屏/AppKit 版本判断 | `Platform` 接口方法，无头实现返回保守值 |
| 插件（`NSConnection`/bundle 动态加载） | `Plugin` 接口 + 静态注册表；`TYExecutablePlugin` 保留接口，动态加载由宿主实现 |

**关键要求**：GUI 相关类的**业务逻辑**（状态机、坐标计算、图像合成、文件路径、
脚本交互）必须完整移植，只把"最终上屏动作"交给后端。
禁止把整个类写成 `{}` 空实现——如确需退化，必须在 `docs/STATUS.md` 注明原因。

无头后端位于 `src/platform/headless/`，`Application` 默认使用它；
它把窗口内容存进 `Image` 并支持 `saveScreenshot()`，便于测试与调试。

---

## 8. 图像/字体细节

- `Bitmap`：RGBA8，非预乘 alpha，行优先，`bytesPerRow = width*4`。
- `Image`：持有一个 `Bitmap` + 逻辑尺寸；`lockFocus` 建立绘图目标栈。
- 合成运算：`Copy`（覆盖，含 alpha 通道直拷）、`SourceOver`（标准 over 混合，
  支持 `fraction` 帧混合）、`Clear`（置透明）、`SourceOut`。
- `Font`：字形度量经 `GlyphProvider` 提供。无头后端使用等宽度量
  （ASCII 宽度 = size/2，全角 = size），行高 = size*1.2。
  `boundingRectForFont()` / `boundingRectForGlyph()` 返回对应矩形。
- 文本绘制：`LayoutManager` 只做"逐字定位绘制"（引擎本身已算好列/行/字距），
  与 `TYStageManager` 的一次画一个字符的用法一致。

---

## 9. 逐文件移植流程（每个单元必须遵守）

1. 读取原 `.h` 与 `.m`（UTF-8 镜像：`CCScripter_objc/source/（Shift_JIS のため下記の方法で読む）...`）。
2. 在 `cpp/include/ty/` 与 `cpp/src/` 按映射规则创建文件。
3. 头部保留原版权注释（BSD）与 `// 原文件：source/Foo.m` 说明。
4. `namespace ty { ... }` 包裹（`spb.cpp`/`lzss.cpp` 等 C 风格函数也放 `ty` 命名空间）。
5. 类声明顺序、成员顺序、方法顺序与原文件保持一致，便于对照审查。
6. 日语注释原样保留（作为移植可读性的一部分）。
7. 删除所有 ObjC 语法：`@interface` `@implementation` `@end` `@property` `@selector`
   `@encode` `@try/@catch`、`[obj msg]`、`retain/release/autorelease/dealloc`。
8. 不允许留下 `TODO: implement later`、空函数体（除有意为之并在 `STATUS.md` 记录）。
9. 不允许修改 `foundation/`、`platform/` 下的**他人**文件；若缺少 API，
   在 `docs/SHIM_REQUESTS.md` 追加一条请求（文件+方法签名+用途），由集成者补。
10. 完成后自检：
    - 每个 `#include` 的文件存在且拼写正确；
    - 所有被调用方法在该类或其基类中已声明（签名一致）；
    - 所有 `switch` 覆盖枚举；
    - 没有未使用且会触发 `-Werror` 的变量（本项目不开 `-Werror`，但尽量干净）。

---

## 10. 构建与验证

```powershell
# Windows（使用仓库内 zig 工具链，见 build.ps1）
.\build.ps1
# 或 CMake
cmake -S cpp -B cpp/build -DCMAKE_CXX_COMPILER="..." ; cmake --build cpp/build
```

验收标准：

- `cpp/` 全树 `-std=c++17` 编译通过（0 error）；
- `tests/smoke_test.cpp` 通过（容器/值/编码/图像/存档往返/解析器）；
- `ccscripter_headless` 可执行文件能加载脚本目录并跑若干脚本命令（无窗口）；
- `docs/STATUS.md` 中所有文件状态为 `done` 或明确标注 `stub(已说明)`。

---

## 11. 已知差异（必须写进 STATUS.md）

1. 存档格式不兼容原 `.msav`（NSArchiver）。
2. Nib 界面改为代码构建；外观依赖后端实现。
3. QuickTime 影片、CD-DA 音轨改为接口（无头后端为空实现）。
4. 字体渲染无头后端为等宽占位（真实字形需后端提供 `GlyphProvider`）。
5. JPEG/PNG 解码需后端或可选 zlib；内置仅 BMP。
6. ObjC 运行时特性（KVC、动态方法解析、分布式通知跨进程）不再支持；
   分布式通知退化为进程内通知。

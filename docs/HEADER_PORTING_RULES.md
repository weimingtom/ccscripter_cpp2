# ヘッダ移植ルール（第 1 波：宣言のみ）

対象：`CCScripter_objc/source/*.h`（99 ファイル）→ `cpp/include/ty/*.h`。
この段階では**宣言だけ**を移植する（関数本体は第 2 波で各 `.cpp` に書く）。

原ファイルの UTF-8 ミラー：`D:\work_dsh\ccscripter\CCScripter_objc\source\*.h`
（原ファイルは Shift_JIS のため、そのままでは読めない。必ずミラーを読むこと）

---

## 1. ファイルの雛形

```cpp
// =============================================================================
//  ty/TYFoo.h
//  移植元：source/TYFoo.h
//  （原ファイルのコメント・著作権表示はそのまま残す）
// =============================================================================
#ifndef TY_TYFOO_H
#define TY_TYFOO_H

#include "ty/Foundation.h"   // 原 #import <Cocoa/Cocoa.h> / <Foundation/Foundation.h>
#include "TYDependency.h" // 原 #import "TYDependency.h"（基底クラス・プロトコル定義を含むものだけ）

namespace ty {

class TYOther;  // 原 @class / ポインタ参照のみのクラスは前方宣言

class TYFoo : public Object {
public:
    // 原 -init... はコンストラクタ、または static Ptr<TYFoo> create...(…)
    TYFoo();

    // ... メソッド宣言 ...

protected:
    // ... メンバ変数 ...
};

}  // namespace ty

#endif  // TY_TYFOO_H
```

- 著作権／BSD ライセンスのコメントブロックは**原文のまま**残す（削らない）。
- 日本語コメントはそのまま残す。
- ファイルは UTF-8（BOM なし）、改行は LF でなくてよい（CRLF 可）。

## 2. 型の対応

| 原 | 移植後 |
| --- | --- |
| `@interface TYFoo : NSObject` | `class TYFoo : public Object` |
| `@interface TYFoo : NSImage` | `class TYFoo : public Image`（`ty/foundation/Image.h`） |
| `@interface TYFoo : NSBitmapImageRep` | `class TYFoo : public Bitmap` |
| `@interface TYFoo : NSView` | `class TYFoo : public View` |
| `@interface TYFoo : NSWindow` | `class TYFoo : public Window` |
| `@interface TYFoo : NSObject <P1,P2>` | `class TYFoo : public Object, public P1, public P2` |
| `NSObject`（基底） | `Object`（`ty/foundation/Object.h`） |
| `id` | 具体型ポインタ（`TYMainController*` 等）。不明なら `Object*` |
| `NSString*` | `std::string`（値） |
| `NSMutableString*` | `std::string` |
| `NSArray*` / `NSMutableArray*` | `Array`（値ハンドル） |
| `NSDictionary*` | `Dictionary` |
| `NSSet*` / `NSMutableSet*` | `Set` |
| `NSNumber*` | `Value` |
| `NSData*` | `Data` |
| `NSImage*`（メンバ／戻り値） | `Ptr<Image>`（所有）または `Image*`（非所有）。**迷ったら `Ptr<Image>`** |
| `NSBitmapImageRep*` | `Ptr<Bitmap>` |
| `NSColor*` | `Color`（値） |
| `NSFont*` | `Font`（値） |
| `NSRect`/`NSPoint`/`NSSize`/`NSRange` | `Rect`/`Point`/`Size`/`Range` |
| `NSDate*` | `Date`（値） |
| `NSFileHandle*` | `FileHandle`（値ハンドル） |
| `NSScanner*` | `Scanner`（値） |
| `NSCharacterSet*` | `CharacterSet`（値） |
| `BOOL` | `bool` |
| `SEL` | `std::function<void()>` / 削除（下記 §5） |
| `IBOutlet id` / `IBOutlet TYFoo*` | 普通のメンバ（`Ptr<TYFoo>` または `TYFoo*`） |
| `void*` / `char*` | `void*` / `const char*`（原コードのバッファはそのまま） |
| `unsigned char*` | `unsigned char*` |
| `NSCoder*` | `Coder&`（`void encodeWithCoder(Coder&) const;` / `bool decodeWithCoder(Coder&);`） |

## 3. メソッド宣言

- `-(戻り値)名前:(型)引数 ラベル:(型)引数` → `戻り値 名前(型 引数, 型 引数);`
  ラベルは捨てる（引数名はラベル名にする）。
- クラスメソッド `+` → `static`。
- `-(id)initWith...` → コンストラクタ `explicit TYFoo(...)`。
  「失敗して nil を返す」可能性があるもの・クラスクラスタ（`+archiverWithContentsOfFile:` 等）は
  `static Ptr<TYFoo> create...(…);` にする（どちらにするかコメントで明記）。
- `-(id)copyWithZone:` → 削除（`Ptr<T>` のコピーで代替）。`-dealloc` → **宣言しない**。
- `-retain`/`-release`/`-autorelease` → 宣言しない。
- `-respondsToSelector:` / `-performSelector:` → 宣言しない（第 2 波で `CommandReceiver` に置換）。
- プロパティ的に使われる getter は `const` を付ける（`Size size() const;`）。
- 同名メソッドの多重定義は引数個数の違いで解決する。同じ個数で衝突する場合のみ
  ラベルを末尾に付ける（`drawImageInRect(...)` 等）。**その場合はコメントで対応を書く**。
- 戻り値が `id` で「数値にも文字列にもなる」もの → `Value`。

## 4. メンバ変数

- 既定は `protected:`（派生クラスからのアクセスを許す。原 ObjC は全公開相当）。
- `id controller;` → `TYMainController* controller = nullptr;`（前方宣言でよい）
- `SEL afterEffectSelector;` → `std::function<void()> afterEffect;`（§5）
- メンバ名は原則そのまま。ただし**同名メソッドと衝突する場合**は末尾に `_` を付ける
  （例：`NSRect textWindowRect;` と `-(NSRect)textWindowRect` → メンバは `textWindowRect_`）。
- ポインタメンバは `= nullptr` で初期化する。
- 配列メンバ（`int values[10000];`）はそのまま配列でよい。
- `NSMutableArray *x;` → `Array x;`（値ハンドルなので初期化不要）。

## 5. セレクタ（SEL）の扱い

原コードは `SEL` をメンバに持ち `performSelector:` で呼ぶ箇所がある。
移植後は**コールバック（`std::function<void()>`）**に置き換える。

```objc
id afterEffectTarget;   SEL afterEffectSelector;   id afterEffectObject;
```
```cpp
TYStageManager* afterEffectTarget = nullptr;
std::function<void()> afterEffectAction;   // 旧 afterEffectSelector + object
Object* afterEffectObject = nullptr;
```

## 6. 定数・マクロ

```objc
#define MULTILINE_CMD_STRINGS @"select",@"selnum",@"selgosel",@"csel"
#define CSEL_SPRITE_NO 500
extern NSString* const CSEL_LABEL;
```
```cpp
inline constexpr int CSEL_SPRITE_NO = 500;
extern const std::string CSEL_LABEL;          // 定義は .cpp（第 2 波）
// 可変長マクロは配列に置き換える
inline const std::vector<std::string> MULTILINE_CMD_STRINGS = {"select", "selnum", "selgosub", "csel"};
```
- `static NSString*` を関数内で初期化しているものは .cpp 側の実装（宣言不要）。
- `typedef enum {...} TYFoo;` は `enum TYFoo { ... };`（値を変えない）。
- `#define` の数値定数は `inline constexpr`。
- extern な `NSString* const` は `extern const std::string`。

## 7. インクルードと前方宣言

- 基底クラス・プロトコル（インターフェース）・値メンバの型は **include する**。
- ポインタ／参照だけで使うクラスは **前方宣言**（`class TYFoo;`）。
  これによりヘッダ間の循環依存を断ち切る。
- 自分が担当外のヘッダは作らない・触らない。存在を前提に `#include "TYOther.h"` と書く。

**インターフェース（プロトコル）の定義場所**（担当外でも include してよい）：
- `TYController` → `ty/TYMainController.h`
- `TYSaveDataCoding` → `ty/TYSaveDataCoding.h`
- `TYDataDecoder` / `TYBitmapDecoder` → `ty/TYDecompresser.h`
- `CommandReceiver` → `ty/foundation/CommandReceiver.h`

プロトコルは次の形で宣言されている前提：
```cpp
class TYController {
public:
    virtual ~TYController() = default;
    virtual void select_action() = 0;
    virtual void cancel_action(Object* sender) = 0;
    virtual void up_action() = 0;
    virtual void down_action() = 0;
    virtual void move_mouse(Point point) = 0;
    virtual void other_action(Value code) = 0;
};
```

## 8. 禁止事項

- メソッド本体の実装（インラインの 1 行 getter/setter は可）。
- 他担当のヘッダの作成・変更、`foundation/` `platform/` の変更。
- `TODO` / 空実装 / 未使用の宣言の放置。
- ObjC 構文の残存（`@interface`, `[obj msg]`, `retain` など）。
- 原ファイルにない新規 API の追加（移植に必要な最小限のヘルパは可。コメントで明記）。

## 9. 報告

完了時に以下を報告する：
1. 作成したファイル一覧
2. 原コードと変えた点（シグネチャ変更・メンバ改名・削除した API とその理由）
3. 他の担当者に必要な前提（例：「TYFoo は CommandReceiver を継承」「TFoo は Image 派生」）

#!/usr/bin/env python3
"""docs/STATUS.md を生成する。

原 Objective-C 実装（CCScripter_objc/source）と本移植（cpp/）を突き合わせ、
ファイルごとの移植状況を表にする。

使い方:
    python cpp/tools/gen_status.py            # docs/STATUS.md を書き出す
    python cpp/tools/gen_status.py --check    # 未移植ファイルがあれば終了コード 1
"""
from __future__ import annotations

import argparse
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, "CCScripter_objc", "source")
CPP = os.path.join(ROOT, "cpp")
INC = os.path.join(CPP, "include", "ty")
SRCDIR = os.path.join(CPP, "src")

# 移植対象外（リソース・生成物・プロジェクトファイル）
SKIP_EXT = {".nib", ".plist", ".strings", ".html", ".pbxproj", ".pbxuser", ".DS_Store"}
SKIP_PREFIX = {"CVS", "Tukuyomi.pbproj", "Japanese.lproj", "English.lproj"}

# 明示的に「移植しない／置き換える」ファイル
REPLACED = {
    "main.m": "cpp/src/main.cpp（無頭エントリに置き換え）",
    "TY-NSStringAddition.m": "cpp/src/foundation/Encoding.cpp（NSString カテゴリ → 自由関数）",
    "Parser/NScrParser.y": "cpp/src/parser/NScrParser.cpp（手書き再帰下降）",
    "Parser/NscrParser.l": "cpp/src/parser/NscrLexer.cpp（手書き字句解析）",
    "Parser/NScrParser.tab.h": "cpp/include/ty/NscrParser.tab.h（公開インターフェース化）",
    "Parser/NscrParser.tab.m": "cpp/src/parser/NScrParser.cpp に統合（bison 生成物）",
    "Parser/NscrParser.m": "cpp/src/parser/NscrLexer.cpp に統合（flex 生成物）",
    "Parser/Makefile": "cpp/CMakeLists.txt に統合",
}


def list_source_files():
    """原実装の .m / .h を列挙する。"""
    result = []
    for dirpath, dirnames, filenames in os.walk(SRC):
        dirnames[:] = [d for d in dirnames if d not in SKIP_PREFIX]
        for name in sorted(filenames):
            if not name.endswith((".m", ".h")):
                continue
            full = os.path.join(dirpath, name)
            rel = os.path.relpath(full, SRC).replace("\\", "/")
            result.append(rel)
    return sorted(result)


def count_lines(path):
    try:
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            return sum(1 for _ in f)
    except OSError:
        return 0


def target_for(rel: str):
    """原ファイルに対応する移植先パスを返す（無ければ None）。"""
    base = os.path.basename(rel)
    stem, ext = os.path.splitext(base)
    if ext == ".h":
        candidate = os.path.join(INC, stem + ".h")
        return candidate if os.path.exists(candidate) else None
    if ext == ".m":
        sub = ""
        if rel.startswith("Parser/"):
            sub = "parser"
        if stem.endswith("_Main"):
            candidate = os.path.join(SRCDIR, "tools", stem + ".cpp")
        elif sub:
            candidate = os.path.join(SRCDIR, sub, stem + ".cpp")
        else:
            candidate = os.path.join(SRCDIR, stem + ".cpp")
        return candidate if os.path.exists(candidate) else None
    return None


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()

    files = list_source_files()
    rows = []
    missing = []
    for rel in files:
        if rel in REPLACED:
            rows.append((rel, count_lines(os.path.join(SRC, rel)), "置換", REPLACED[rel]))
            continue
        target = target_for(rel)
        if target is None:
            missing.append(rel)
            rows.append((rel, count_lines(os.path.join(SRC, rel)), "未移植", "-"))
        else:
            rel_target = os.path.relpath(target, ROOT).replace("\\", "/")
            note = os.path.basename(rel_target)
            rows.append((rel, count_lines(os.path.join(SRC, rel)), "移植済", rel_target))

    done = sum(1 for r in rows if r[2] == "移植済")
    replaced = sum(1 for r in rows if r[2] == "置換")
    total = len(rows)

    out = []
    out.append("# 移植状況（ファイル単位）")
    out.append("")
    out.append("原実装 `CCScripter_objc/source` の各ファイルと、本移植 `cpp/` の対応表。")
    out.append("`python cpp/tools/gen_status.py` で再生成できます。")
    out.append("")
    out.append(f"- 原ファイル総数: **{total}**")
    out.append(f"- 移植済: **{done}**")
    out.append(f"- 置換（設計上、別ファイルに統合）: **{replaced}**")
    out.append(f"- 未移植: **{len(missing)}**")
    out.append("")
    out.append("## 既知の差異")
    out.append("")
    out.append("1. セーブデータ形式は原 Mac 版（NSArchiver バイナリ）と互換でない。")
    out.append("   移植後はプロパティリスト（Coder/DictionaryCoder）で保存する。")
    out.append("2. `.nib` による UI はコードで構築する（`platform/Menu.h`, `platform/Controls.h`）。")
    out.append("3. QuickTime（`NSMovie`/`NSMovieView`）と CD-DA は `MoviePlayer` インターフェースに置換。")
    out.append("   無頭バックエンドは状態のみ保持する。")
    out.append("4. フォント描画は無頭バックエンドでは矩形代替。実字形は `GlyphProvider` を差し替えて供給する。")
    out.append("5. 画像デコードは BMP を内蔵。PNG/JPEG は `ImageCodec::registerDecoder` で追加する。")
    out.append("6. ObjC ランタイム機能（KVC、動的メソッド解決、NSConnection によるプラグイン）は非対応。")
    out.append("   プラグインは静的レジストリ方式に置換。")
    out.append("7. `ConvertImageWithMaskImage` は原実装のバグ（マスク画像ではなく元画像を参照）を修正している。")
    out.append("")
    out.append("## ファイル対応表")
    out.append("")
    out.append("| 原ファイル | 行数 | 状態 | 移植先 |")
    out.append("| --- | ---: | --- | --- |")
    for rel, lines, status, note in rows:
        mark = {"移植済": "移植済", "置換": "置換", "未移植": "未移植"}[status]
        out.append(f"| `source/{rel}` | {lines} | {mark} | `{note}` |")
    out.append("")

    target = os.path.join(CPP, "docs", "STATUS.md")
    os.makedirs(os.path.dirname(target), exist_ok=True)
    with open(target, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out))

    print(f"wrote {target}: total={total} done={done} replaced={replaced} missing={len(missing)}")
    if missing:
        print("missing:")
        for m in missing:
            print("  " + m)
    if args.check and missing:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_sjis_table.py -- Shift_JIS(CP932) -> Unicode 対応表ジェネレータ

NScripter のスクリプト（nscript.dat / .sar / .nsa）は Shift_JIS(CP932) で
書かれている。CCScripter の C++ 移植では UTF-8 を内部表現にするため、
自己完結した SJIS<->UTF-8 変換表が必要になる。本スクリプトは Python の
`cp932` コーデックを使ってその表を生成し、C++ のインクルードファイル

    cpp/src/foundation/SjisTable.inc

を書き出す。

生成される内容（すべて namespace ty { namespace sjis_detail { ... } } 内で
使える純粋な宣言。インクルードガード付き）:

    struct SjisPair { unsigned short sjis; unsigned short unicode; };
    static const SjisPair kSjisPairs[];        // 2 バイトコード（sjis 昇順）
    static const unsigned int kSjisPairCount;
    static const unsigned short kSjisSingle[256];  // 1 バイトコード

表の形:
  * 2 バイトコードは「sjis で昇順に並んだ (sjis, unicode) ペアの配列」に
    する（0x100*0x100 の二次元配列だと 128KB のうち大半が空になり、
    キャッシュにも載らない）。二分探索で引く。
  * 1 バイトコードは 256 要素の表。ASCII は恒等、半角カタカナ
    (0xA1-0xDF) は U+FF61-U+FF9F に対応する。0 は「未定義」を表す
    （0x00 のみ例外的に U+0000 として有効）。

使い方:
    python gen_sjis_table.py                # 既定の場所へ書き出す
    python gen_sjis_table.py --out FOO.inc  # 出力先を指定
    python gen_sjis_table.py --check        # 書き出さずに検証だけ行う
    python gen_sjis_table.py --windows-extensions
                                           # 0x80/0xA0/0xFD-0xFF も
                                           # Windows CP932 と同じく写像する

既定では 1 バイトコードは 0x00-0x7F と 0xA1-0xDF だけを有効とする
（厳密な Shift_JIS / JIS X 0201 の範囲）。0x80, 0xA0, 0xFD-0xFF は
Windows の CP932 では私用領域などに写像されるが、原実装が使っていた
NSShiftJISStringEncoding はこれらを不正バイトとして扱うため、既定では
U+FFFD に置換する。--windows-extensions を付けると Python の cp932 と
完全に一致する表になる。

このスクリプトは標準ライブラリのみを使う（Python 3.6+）。
"""

import argparse
import os
import re
import sys

# ---------------------------------------------------------------------------
# コード範囲の定義
# ---------------------------------------------------------------------------
# 2 バイトコードの先行バイト（0x81-0x9F, 0xE0-0xFC）と
# 後続バイト（0x40-0x7E, 0x80-0xFC）
LEAD_RANGES = ((0x81, 0x9F), (0xE0, 0xFC))
TRAIL_RANGES = ((0x40, 0x7E), (0x80, 0xFC))

# 1 バイトコード: ASCII と半角カタカナ
SINGLE_RANGES = ((0x00, 0x7F), (0xA1, 0xDF))
# Windows CP932 の拡張（0x80, 0xA0, 0xFD-0xFF）
SINGLE_WINDOWS_EXTRA = ((0x80, 0x80), (0xA0, 0xA0), (0xFD, 0xFF))

CODEC = "cp932"
DEFAULT_OUT = os.path.join(
    os.path.dirname(os.path.abspath(__file__)), os.pardir, "src", "foundation", "SjisTable.inc"
)

# 生成ファイルは 500KB 未満に保つ（この規模なら 250KB 前後）
MAX_FILE_SIZE = 500 * 1024


def _expand(ranges):
    for lo, hi in ranges:
        for value in range(lo, hi + 1):
            yield value


def build_tables(windows_extensions=False):
    """(pairs, singles) を返す。

    pairs  : [(sjis16, unicode), ...]  sjis 昇順・重複なし
    singles: [unicode or 0] * 256       0 は未定義（0x00 のみ有効値 0）
    """
    # --- 1 バイトコード -----------------------------------------------------
    single_ranges = list(SINGLE_RANGES)
    if windows_extensions:
        single_ranges += list(SINGLE_WINDOWS_EXTRA)

    singles = [0] * 256
    for b in _expand(single_ranges):
        try:
            text = bytes([b]).decode(CODEC)
        except UnicodeDecodeError:
            continue
        if len(text) != 1:
            continue
        cp = ord(text)
        if cp > 0xFFFF:
            # CP932 は BMP のみだが、念のため
            continue
        singles[b] = cp

    # --- 2 バイトコード -----------------------------------------------------
    pairs = []
    for lead in _expand(LEAD_RANGES):
        for trail in _expand(TRAIL_RANGES):
            try:
                text = bytes([lead, trail]).decode(CODEC)
            except UnicodeDecodeError:
                continue
            if len(text) != 1:
                # CP932 では 2 バイトコードが 2 文字に分解することはない
                continue
            cp = ord(text)
            if cp > 0xFFFF:
                # BMP 外は表に持てないので捨てる（CP932 では起こらない）
                continue
            pairs.append(((lead << 8) | trail, cp))

    pairs.sort(key=lambda p: p[0])
    # 念のため sjis の重複を排除（起こらないはず）
    deduped = []
    for sjis, cp in pairs:
        if deduped and deduped[-1][0] == sjis:
            continue
        deduped.append((sjis, cp))
    return deduped, singles


def canonical_encoder(pairs, singles):
    """sjis の小さい方を優先する逆引き表（Python の cp932 符号化と一致する）。

    CP932 には同じ Unicode 文字に複数の SJIS コードが対応する重複がある
    （NEC/IBM 拡張など 398 文字）。Python の cp932 エンコーダはそのうち
    最も小さいコードを選ぶので、同じ規則で逆引きを作れば挙動が一致する。
    """
    best = {}
    for b in range(256):
        cp = singles[b]
        if b == 0 or cp != 0:
            if cp not in best or b < best[cp]:
                best[cp] = b
    for sjis, cp in pairs:
        if cp not in best or sjis < best[cp]:
            best[cp] = sjis
    return best


# ---------------------------------------------------------------------------
# 出力
# ---------------------------------------------------------------------------
HEADER = """\
// =============================================================================
//  ty/foundation/SjisTable.inc
//  Shift_JIS(CP932) <-> Unicode 対応表（自動生成ファイル / 手で編集しないこと）
//
//  生成元：cpp/tools/gen_sjis_table.py
//  生成方法：
//      python cpp/tools/gen_sjis_table.py
//  使用箇所：cpp/src/foundation/Encoding.cpp
//      namespace ty { namespace sjis_detail { #include "SjisTable.inc" } }
//
//  内容：
//    kSjisPairs      - 2 バイトコード。sjis 昇順（二分探索用）
//    kSjisSingle     - 1 バイトコード 256 要素。0 は未定義（0x00 のみ有効）
//
//  Python @PYVER@ / codec "cp932" / 2 バイト @PAIRCOUNT@ 件 /
//  1 バイト @SINGLECOUNT@ 件 / Windows 拡張 @WINDOWSEXT@
// =============================================================================
#ifndef TY_FOUNDATION_SJIS_TABLE_INC
#define TY_FOUNDATION_SJIS_TABLE_INC

// 1 バイト / 2 バイト共通の (SJIS コード, Unicode コードポイント) 対
struct SjisPair {
    unsigned short sjis;
    unsigned short unicode;
};

// 2 バイトコード（先行バイト 0x81-0x9F, 0xE0-0xFC / 後続 0x40-0x7E, 0x80-0xFC）
// sjis の昇順に並んでいるので二分探索で引ける。
static const SjisPair kSjisPairs[] = {
"""

FOOTER = """\
};

// kSjisPairs の要素数
static const unsigned int kSjisPairCount = @PAIRCOUNT@u;

// 1 バイトコード。0 は「未定義」を表す（0x00 だけは U+0000 として有効）。
// 0x00-0x7F は ASCII の恒等写像、0xA1-0xDF は半角カタカナ (U+FF61-U+FF9F)。
static const unsigned short kSjisSingle[256] = {
@SINGLEROWS@};

#endif  // TY_FOUNDATION_SJIS_TABLE_INC
"""


def format_pairs(pairs, per_line=4):
    lines = []
    chunk = []
    for sjis, cp in pairs:
        chunk.append("{{0x{0:04X}, 0x{1:04X}}}".format(sjis, cp))
        if len(chunk) == per_line:
            lines.append("    " + ", ".join(chunk) + ",")
            chunk = []
    if chunk:
        lines.append("    " + ", ".join(chunk) + ",")
    return "\n".join(lines) + "\n"


def format_singles(singles, per_line=8):
    lines = []
    chunk = []
    for b in range(256):
        chunk.append("0x{0:04X}".format(singles[b]))
        if len(chunk) == per_line:
            lines.append("    " + ", ".join(chunk) + ",")
            chunk = []
    if chunk:
        lines.append("    " + ", ".join(chunk) + ",")
    return "\n".join(lines) + "\n"


def render(pairs, singles, windows_extensions):
    single_count = sum(1 for b in range(256) if b == 0 or singles[b] != 0)
    header = HEADER
    for key, value in (
        ("@PYVER@", ".".join(str(v) for v in sys.version_info[:3])),
        ("@PAIRCOUNT@", str(len(pairs))),
        ("@SINGLECOUNT@", str(single_count)),
        ("@WINDOWSEXT@", "有効" if windows_extensions else "無効"),
    ):
        header = header.replace(key, value)
    footer = FOOTER.replace("@PAIRCOUNT@", str(len(pairs))).replace(
        "@SINGLEROWS@", format_singles(singles)
    )
    return header + format_pairs(pairs) + footer


# ---------------------------------------------------------------------------
# 検証
# ---------------------------------------------------------------------------
PAIR_RE = re.compile(r"\{\s*0x([0-9A-Fa-f]{4})\s*,\s*0x([0-9A-Fa-f]{4})\s*\}")


def parse_emitted(text):
    """書き出した .inc を読み直して表を復元する（生成結果の自己検証）。"""
    start = text.index("kSjisPairs[] = {")
    end = text.index("kSjisPairCount")
    pairs = [(int(m.group(1), 16), int(m.group(2), 16)) for m in PAIR_RE.finditer(text[start:end])]

    single_start = text.index("kSjisSingle[256] = {")
    single_end = text.index("};", single_start)
    values = [int(v, 16) for v in re.findall(r"0x([0-9A-Fa-f]{4})", text[single_start:single_end])]
    return pairs, values


# CP932（Windows）では、JIS X 0208 由来の互換文字が「復号できない」
# 方向の写像として存在する。Python の cp932 エンコーダはこれらを次のコードに
# 符号化するが、そのコードを復号すると別の文字（全角形）になる。
#   U+00A2 -> 0x8191 (￠) / U+00A3 -> 0x8192 (£) / U+00AC -> 0x81CA (￢)
#   U+2016 -> 0x8161 (∥) / U+2212 -> 0x817C (－) / U+301C -> 0x8160 (～)
# 表は「復号方向」だけを持つので、これらは逆引きに現れない。
COMPAT_ONEWAY = {
    0x00A2: 0x8191,
    0x00A3: 0x8192,
    0x00AC: 0x81CA,
    0x2016: 0x8161,
    0x2212: 0x817C,
    0x301C: 0x8160,
}

# 既定モードで落とす Windows CP932 の 1 バイト拡張
WINDOWS_EXTRA_CODEPOINTS = {0x0080, 0xF8F0, 0xF8F1, 0xF8F2, 0xF8F3}


def decode_code(code):
    """SJIS コード（1 or 2 バイト）を復号する。復号できなければ None。"""
    raw = bytes([code]) if code < 0x100 else bytes([code >> 8, code & 0xFF])
    try:
        text = raw.decode(CODEC)
    except UnicodeDecodeError:
        return None
    return ord(text) if len(text) == 1 else None


def verify(pairs, singles, windows_extensions):
    """表の内容を Python の cp932 と突き合わせる。問題があれば例外。"""
    problems = []

    if not (9000 <= len(pairs) <= 10000):
        problems.append("2 バイトコード件数が想定外: {0}".format(len(pairs)))

    # sjis 昇順か
    for i in range(1, len(pairs)):
        if pairs[i - 1][0] >= pairs[i][0]:
            problems.append("kSjisPairs が sjis 昇順でない: {0}".format(i))
            break

    # 全ペアが Python の cp932 で復号できるか
    # （同じ Unicode 文字に複数の SJIS コードが対応する重複があるため、
    #   符号化の逆方向は一致しない。ここでは復号方向だけを検証する）
    for sjis, cp in pairs:
        lead, trail = sjis >> 8, sjis & 0xFF
        if not (0x81 <= lead <= 0x9F or 0xE0 <= lead <= 0xFC):
            problems.append("先行バイトが範囲外: 0x{0:02X}".format(lead))
            break
        if not (0x40 <= trail <= 0x7E or 0x80 <= trail <= 0xFC):
            problems.append("後続バイトが範囲外: 0x{0:02X}".format(trail))
            break
        if decode_code(sjis) != cp:
            problems.append("復号不一致: sjis=0x{0:04X} cp=U+{1:04X}".format(sjis, cp))
            break

    # 1 バイト表
    for b in range(256):
        cp = singles[b]
        if b != 0 and cp == 0:
            # 未定義扱い。Python が写像するバイトは既定モードではここに来る
            decoded = decode_code(b)
            if decoded is None:
                continue
            if decoded not in WINDOWS_EXTRA_CODEPOINTS:
                problems.append("1 バイト表の欠落: 0x{0:02X} (U+{1:04X})".format(b, decoded))
                break
            continue
        if b == 0:
            if cp != 0:
                problems.append("0x00 の写像が U+0000 でない")
            continue
        if decode_code(b) != cp:
            problems.append("1 バイト表の不一致: 0x{0:02X}".format(b))
            break

    # 逆引き（sjis 最小優先）が Python の符号化と一致するか
    best = canonical_encoder(pairs, singles)
    exact_diff = 0
    for cp, sjis in sorted(best.items()):
        raw = chr(cp).encode(CODEC)
        code = (raw[0] << 8) | raw[1] if len(raw) == 2 else raw[0]
        if code != sjis:
            exact_diff += 1
            if exact_diff <= 5:
                problems.append(
                    "逆引きが Python の選択と不一致: U+{0:04X} -> 0x{1:04X} (Python 0x{2:04X})".format(
                        cp, sjis, code
                    )
                )
        # 符号化した結果は元の文字に戻らなければならない
        if decode_code(code) != cp:
            problems.append("符号化の往復が壊れている: U+{0:04X}".format(cp))
            break

    # Python が符号化できる文字をすべてカバーしているか
    missing = set()
    for cp in range(0x10000):
        try:
            chr(cp).encode(CODEC)
        except UnicodeEncodeError:
            continue
        if cp not in best and cp not in COMPAT_ONEWAY:
            missing.add(cp)
    expected_missing = (
        set() if windows_extensions else set(WINDOWS_EXTRA_CODEPOINTS)
    )
    if missing != expected_missing:
        problems.append(
            "未カバーの符号化可能文字が想定外: {0}".format(
                ", ".join("U+{0:04X}".format(cp) for cp in sorted(missing)) or "(なし)"
            )
        )

    if problems:
        raise SystemExit("検証失敗:\n  " + "\n  ".join(problems))

    return {"pair_count": len(pairs), "exact_diff": exact_diff}


def main(argv=None):
    ap = argparse.ArgumentParser(description="Shift_JIS(CP932) 対応表を生成する")
    ap.add_argument("--out", default=DEFAULT_OUT, help="出力先 (.inc)")
    ap.add_argument("--check", action="store_true", help="書き出さずに検証だけ行う")
    ap.add_argument(
        "--windows-extensions",
        action="store_true",
        help="0x80/0xA0/0xFD-0xFF も Windows CP932 と同じく写像する",
    )
    args = ap.parse_args(argv)

    out_path = os.path.normpath(args.out)
    pairs, singles = build_tables(args.windows_extensions)
    text = render(pairs, singles, args.windows_extensions)

    stats = verify(pairs, singles, args.windows_extensions)

    # 書き出したものを読み直して一致を確認する
    re_pairs, re_singles = parse_emitted(text)
    if re_pairs != pairs:
        raise SystemExit("自己検証失敗: kSjisPairs が読み戻しで一致しない")
    if len(re_singles) != 256 or any(
        re_singles[b] != singles[b] for b in range(256)
    ):
        raise SystemExit("自己検証失敗: kSjisSingle が読み戻しで一致しない")

    payload = text.encode("utf-8")
    if len(payload) > MAX_FILE_SIZE:
        raise SystemExit(
            "生成サイズが大きすぎる: {0} bytes (上限 {1})".format(len(payload), MAX_FILE_SIZE)
        )

    single_count = sum(1 for b in range(256) if b == 0 or singles[b] != 0)
    print("Shift_JIS(CP932) 表: 2 バイト {0} 件 / 1 バイト {1} 件".format(len(pairs), single_count))
    print("ファイルサイズ: {0} bytes".format(len(payload)))
    print("Python cp932 との逆引き不一致: {0} 件".format(stats["exact_diff"]))

    if args.check:
        print("--check のため書き出しは行わない")
        return 0

    out_dir = os.path.dirname(out_path)
    if out_dir and not os.path.isdir(out_dir):
        os.makedirs(out_dir)
    # UTF-8 / BOM なし / LF
    with open(out_path, "w", encoding="utf-8", newline="\n") as fp:
        fp.write(text)
    print("書き出し: {0}".format(out_path))
    return 0


if __name__ == "__main__":
    sys.exit(main())

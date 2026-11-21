// =============================================================================
//  ty/TY_NSDataAddtion.cpp
//  移植元：source/TY_NSDataAddtion.m
//  原実装は NSData / NSMutableData のカテゴリだった。移植後は Data を第一引数に
//  取る自由関数にしている。
// =============================================================================
#include "TY_NSDataAddtion.h"

namespace ty {

// 移植元：-[NSData(TYBitAccess) getBitAtIndex:]
//   ビット列をバイト列とみなし、aIndex ビット目（各バイト内は LSB 先）を 0/1 で返す。
int getBitAtIndex(const Data& data, unsigned int aIndex) {
    const size_t byteIndex = static_cast<size_t>(aIndex >> 3);
    // 原実装は「length < byteIndex」で 0 を返していたため、
    // byteIndex == length のときに 1 バイト余分に読んでいた。移植後は範囲外を 0 にする。
    if (byteIndex >= data.length()) {
        return 0;
    }
    return (*(data.bytes() + byteIndex)) & (1 << (aIndex & 0x7));
}

// 移植元：-[NSMutableData(TYBitAccess) setBit:atIndex:]
void setBit(Data& data, int aBit, unsigned int aIndex) {
    const unsigned int needLength = (aIndex >> 3) + 1u;
    unsigned char* setptr = nullptr;

    if (data.length() < needLength) {
        data.setLength(needLength);
        if (!aBit) {
            return;
        }
        *(data.mutableBytes() + (aIndex >> 3)) |= static_cast<unsigned char>(1 << (aIndex & 0x7));
        return;
    }

    setptr = data.mutableBytes() + (aIndex >> 3);
    if (aBit) {
        *setptr = static_cast<unsigned char>(*setptr | (1 << (aIndex & 0x7)));
    } else {
        *setptr = static_cast<unsigned char>(*setptr & ~(1 << (aIndex & 0x7)));
    }
}

// 移植元：-[NSMutableData(TY_NSDataAddtion) XORMaskToAllBytes:]
void XORMaskToAllBytes(Data& data, unsigned char code) {
    unsigned char* byte = data.mutableBytes();
    if (!byte) return;
    const int len = static_cast<int>(data.length());
    for (int i = 0; i < len; ++i, ++byte) {
        *byte = static_cast<unsigned char>(*byte ^ code);
    }
}

}  // namespace ty

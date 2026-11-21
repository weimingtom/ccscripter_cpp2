// =============================================================================
//  ty/TYConstStringArgment.cpp
//  移植元：source/Parser/TYConstStringArgment.m
// =============================================================================
#include "TYConstStringArgment.h"

namespace ty {

TYConstStringArgment::TYConstStringArgment(std::string string) : string_(std::move(string)) {}

// 原 +argmentWithString:
ArgmentPtr TYConstStringArgment::argmentWithString(const std::string& string) {
    return std::make_shared<TYConstStringArgment>(string);
}

TYArgType TYConstStringArgment::argType() const { return TYConstStringArgType; }

std::string TYConstStringArgment::stringObj() const { return string_; }

}  // namespace ty

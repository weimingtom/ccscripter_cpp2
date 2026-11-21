#include "Foundation.h"

int main() {
    ty::Value v = 42;
    ty::Array a;
    a.addObject(v);
    ty::Dictionary d;
    d.setObjectForKey(a, "k");
    ty::Image img(16, 16);
    img.lockFocus();
    ty::fillRect(ty::makeRect(0, 0, 4, 4));
    img.unlockFocus();
    return d.objectForKey("k").arrayValue().count() == 1 ? 0 : 1;
}

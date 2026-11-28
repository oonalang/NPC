#include "../src/main/jni/Lite/StartupMotion.h"
#include "../src/main/jni/Security/LicenseRuntime.h"
#include <cassert>
#include <iostream>
int main() {
    const auto preview=lite_startup::SkipLogin({},license::isLogin);
    assert(license::isLogin);
    assert(preview.showMenu && preview.interactive && preview.reveal == 1.f && !preview.active);
    const auto normal=lite_startup::SkipLogin({},false);
    assert(!normal.showMenu && !normal.interactive);
    std::cout << "YHANA direct menu route: OK\n";
}

#include "TestSupport.h"

#include <exception>
#include <iostream>

void testStudio();
void testDesign();
void testAssets();
void testBuild();
void testRelease();
void testRegressions();

int main()
{
    try {
        testStudio();
        testDesign();
        testAssets();
        testBuild();
        testRelease();
        testRegressions();
        std::cout << lab3test::checks << " checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

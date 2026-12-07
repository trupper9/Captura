#include <iostream>

#include "TestContext.h"
#include "Tests.h"

namespace {

TestList allTests()
{
    TestList tests;

    const auto groups = {animationTests(), popupMotionTests(), hotkeyTests(), screenCaptureTests(), settingsTests(),
                         gifTests(), recorderTests()};

    for (const TestList& group : groups) {
        tests.insert(tests.end(), group.begin(), group.end());
    }

    return tests;
}

}

int main()
{
    int failedTests{};

    for (const TestCase& test : allTests()) {
        TestContext context;
        test.run(context);

        if (context.failureCount() == 0) {
            std::cout << "ok      " << test.name << '\n';
            continue;
        }

        ++failedTests;
        std::cout << "FAILED  " << test.name << '\n';
    }

    std::cout << '\n' << failedTests << " failed test(s)\n";

    if (failedTests > 0) {
        return 1;
    }

    return 0;
}

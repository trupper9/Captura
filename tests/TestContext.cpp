#include "TestContext.h"

#include <cmath>
#include <iostream>

namespace {

constexpr double TOLERANCE = 1e-4;

}

void TestContext::check(bool condition, std::string_view description, std::source_location location)
{
    if (condition) {
        return;
    }

    ++m_failureCount;
    std::cout << "    failed: " << description << " (" << location.file_name() << ':' << location.line() << ")\n";
}

void TestContext::checkNear(double actual, double expected, std::string_view description,
                            std::source_location location)
{
    if (std::abs(actual - expected) <= TOLERANCE) {
        return;
    }

    ++m_failureCount;
    std::cout << "    failed: " << description << ": got " << actual << ", expected " << expected << " ("
              << location.file_name() << ':' << location.line() << ")\n";
}

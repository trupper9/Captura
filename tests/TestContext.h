#ifndef CAPTURA_TEST_CONTEXT_H
#define CAPTURA_TEST_CONTEXT_H

#include <source_location>
#include <string_view>
#include <vector>

// Collects the result of the checks made by one test run. Passed to every test, so there is no global state.
class TestContext
{
public:
    void check(bool condition, std::string_view description,
               std::source_location location = std::source_location::current());
    void checkNear(double actual, double expected, std::string_view description,
                   std::source_location location = std::source_location::current());

    int failureCount() const { return m_failureCount; }

private:
    int m_failureCount{};
};

struct TestCase {
    std::string_view name;
    void (*run)(TestContext& context);
};

using TestList = std::vector<TestCase>;

#endif

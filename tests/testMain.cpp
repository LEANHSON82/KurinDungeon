#include <cstdio>
#include <vector>
#include <raylib.h>
#include "data/gameData.h"
#include "language/language.h"
#include "testing.h"
#include "combat/clash.h"

struct TestCase
{
    std::string name;
    std::function<void()> body;
};

static std::vector<TestCase> &GetTests()
{
    static std::vector<TestCase> tests;
    return tests;
}

static int failures = 0;

void AddTest(const std::string &name, const std::function<void()> &body)
{
    GetTests().push_back({name, body});
}

void Fail(const char *file, int line, const std::string &message)
{
    failures++;
    std::printf("    FAILED %s:%d: %s\n", file, line, message.c_str());
}

int main()
{
    if (!LoadGameData())
    {
        return 1;
    }
    SetTraceLogLevel(LOG_NONE);
    SetLanguage(Language::English);
    int failedTests = 0;
    for (const TestCase &test : GetTests())
    {
        int before = failures;
        UseEvenDice(false);
        test.body();
        bool passed = failures == before;
        std::printf("%s %s\n", passed ? "ok  " : "FAIL", test.name.c_str());
        if (!passed)
        {
            failedTests++;
        }
    }

    int total = static_cast<int>(GetTests().size());
    std::printf("\n%d tests, %d passed, %d failed\n", total, total - failedTests, failedTests);
    return failedTests == 0 ? 0 : 1;
}

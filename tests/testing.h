#pragma once
#include <functional>
#include <string>

void AddTest(const std::string &name, const std::function<void()> &body);
void Fail(const char *file, int line, const std::string &message);

struct TestRegistration
{
    TestRegistration(const std::string &name, const std::function<void()> &body) { AddTest(name, body); }
};

#define TEST(name)                                         \
    static void name();                                    \
    static const TestRegistration name##Registration(#name, name); \
    static void name()

#define CHECK(condition)                         \
    if (!(condition))                            \
    {                                            \
        Fail(__FILE__, __LINE__, #condition);    \
    }

#define CHECK_EQUAL(actual, expected)                                                                              \
    if (!((actual) == (expected)))                                                                                 \
    {                                                                                                              \
        Fail(__FILE__, __LINE__, std::string(#actual) + " is " + std::to_string(actual) + ", expected " + std::to_string(expected)); \
    }

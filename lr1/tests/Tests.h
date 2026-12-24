#pragma once

#include <iostream>
#include <stdexcept>
#include <typeinfo>

void check(const char* name, bool passed, const char* expression, const char* file, int line);

#define SUITE(name) (std::cout << "\n=== " << name << " ===\n")
#define CHECK(name, expression) check(name, (expression), #expression, __FILE__, __LINE__)

template <class Exception, class Action>
bool throwsExactly(Action action) {
    try {
        action();
    } catch (const Exception& error) {
        return typeid(error) == typeid(Exception);
    } catch (...) {
        return false;
    }
    return false;
}

#define CHECK_THROWS(name, exception, expression) \
    check(name, throwsExactly<exception>([&] { (void)(expression); }), \
          #expression " -> " #exception, __FILE__, __LINE__)

void test_AVLTree();
void test_Set();
void test_DynamicArray();

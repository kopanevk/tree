#pragma once

#include "containers/DynamicArray.h"
#include "tree/AVLTree.h"
#include <exception>
#include <initializer_list>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <typeinfo>

namespace Test {
    using IntTree = AVLTree<int, int>;

    IntTree MakeTree(std::initializer_list<IntTree::KeyValue> entries);
    void CheckKeys(const IntTree& tree, std::initializer_list<int> expected);

    struct KeyAtDepth {
        int key;
        int depth;
    };
    void CheckShape(const IntTree& tree, std::initializer_list<KeyAtDepth> expected);
    int CheckBalance(std::span<const int> depths, int depth);

    template <class T>
    DynamicArray<T> MakeArray(std::initializer_list<T> items);

    class Runner {
    private:
        int passed_ = 0;
        int failed_ = 0;

    public:
        void Run(const char* name, void (*test)());
        int Report() const;
    };

    void Check(bool condition, const char* expression, const char* file, int line);

    template <class Exception, class Action>
    void Throws(Action action, const char* expression, const char* file, int line);
}

// Sequence<int>* array = ((Sequence<int>*) new ArraySequence<int>{....});

// [] () {}
#define CHECK(expression) Test::Check(bool(expression), #expression, __FILE__, __LINE__)
#define THROWS(exception, expression) \
    Test::Throws<exception>([&] { (void)(expression); }, #expression, __FILE__, __LINE__)

void RunAVLTreeCoreTests(Test::Runner& runner);
void RunAVLTreeOperationsTests(Test::Runner& runner);
void RunSetTests(Test::Runner& runner);

#include "Tests.tpp"

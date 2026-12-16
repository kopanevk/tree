namespace Test {
    template <class T>
    DynamicArray<T> MakeArray(std::initializer_list<T> items) {
        return DynamicArray<T>(items.begin(), static_cast<int>(items.size()));
    }

    template <class Exception, class Action>
    void Throws(Action action, const char* expression, const char* file, int line) {
        try {
            action();
        } catch (const Exception& error) {
            Check(typeid(error) == typeid(Exception), expression, file, line);
            return;
        }
        Check(false, expression, file, line);
    }
}

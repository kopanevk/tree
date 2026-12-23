#include <utility>

template <class T>
Set<T>::Set(Tree tree) : tree_(std::move(tree)) {
}

template <class T>
Set<T>::Set(const DynamicArray<T>& items) {
    for (int i = 0; i < items.GetSize(); ++i)
        Insert(items[i]);
}

template <class T>
bool Set<T>::Insert(T value) {
    return tree_.Insert(std::move(value), {});
}

template <class T>
bool Set<T>::Remove(const T& value) {
    return tree_.Remove(value);
}

template <class T>
bool Set<T>::Contains(const T& value) const {
    return tree_.Contains(value);
}

template <class T>
std::size_t Set<T>::GetCount() const noexcept {
    return tree_.GetCount();
}

template <class T>
Set<T> Set<T>::Union(const Set& other) const {
    return Set(tree_ + other.tree_);
}

template <class T>
Set<T> Set<T>::Intersection(const Set& other) const {
    return Where([&other](const T& value) { return other.Contains(value); });
}

template <class T>
Set<T> Set<T>::Difference(const Set& other) const {
    return Where([&other](const T& value) { return !other.Contains(value); });
}

template <class T>
bool Set<T>::IsSubsetOf(const Set& other) const {
    if (GetCount() > other.GetCount())
        return false;

    auto enumerator = tree_.GetEnumerator();
    while (enumerator->MoveNext()) {
        if (!other.Contains(enumerator->GetCurrent().key))
            return false;
    }
    return true;
}

template <class T>
bool Set<T>::operator==(const Set& other) const {
    return tree_ == other.tree_;
}

template <class T>
bool Set<T>::operator!=(const Set& other) const {
    return !(*this == other);
}

template <class T>
void Set<T>::ForEach(const std::function<void(const T&)>& action) const {
    tree_.ForEach([&](const auto& entry) { action(entry.key); });
}

template <class T>
template <class U>
Set<U> Set<T>::Map(const std::function<U(const T&)>& function) const {
    Set<U> result;
    ForEach([&](const T& value) { result.Insert(function(value)); });
    return result;
}

template <class T>
Set<T> Set<T>::Where(const std::function<bool(const T&)>& predicate) const {
    return Set(tree_.Where([&](const auto& entry) { return predicate(entry.key); }));
}

template <class T>
template <class A>
A Set<T>::Reduce(const std::type_identity_t<std::function<A(const T&, A)>>& function,
                 A initial) const {
    return tree_.Reduce([&](const auto& entry, A&& accumulated) {
        return function(entry.key, std::move(accumulated));
    }, std::move(initial));
}

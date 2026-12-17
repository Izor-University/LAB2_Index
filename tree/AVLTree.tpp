// --- Высота и повороты ---
template <class T, class Compare>
int AVLTreeBase<T, Compare>::Height(const Node* node) {
    return node ? node->height : 0;
}

template <class T, class Compare>
void AVLTreeBase<T, Compare>::UpdateHeight(Node* node) {
    int left = Height(node->left.get());
    int right = Height(node->right.get());
    node->height = (left > right ? left : right) + 1;
}

template <class T, class Compare>
int AVLTreeBase<T, Compare>::BalanceFactor(const Node* node) {
    return Height(node->left.get()) - Height(node->right.get());
}

template <class T, class Compare>
int AVLTreeBase<T, Compare>::CheckHeight(const Node* node) {
    if (!node) {
        return 0;
    }
    int left = CheckHeight(node->left.get());
    int right = CheckHeight(node->right.get());
    if (left < 0 || right < 0 || left - right > 1 || right - left > 1) {
        return -1;
    }
    int height = (left > right ? left : right) + 1;
    return node->height == height ? height : -1;
}

template <class T, class Compare>
void AVLTreeBase<T, Compare>::RotateLeft(std::unique_ptr<Node>& node) {
    std::unique_ptr<Node> newRoot = std::move(node->right);
    node->right = std::move(newRoot->left);
    UpdateHeight(node.get());
    newRoot->left = std::move(node);
    UpdateHeight(newRoot.get());
    node = std::move(newRoot);
}

template <class T, class Compare>
void AVLTreeBase<T, Compare>::RotateRight(std::unique_ptr<Node>& node) {
    std::unique_ptr<Node> newRoot = std::move(node->left);
    node->left = std::move(newRoot->right);
    UpdateHeight(node.get());
    newRoot->right = std::move(node);
    UpdateHeight(newRoot.get());
    node = std::move(newRoot);
}

template <class T, class Compare>
void AVLTreeBase<T, Compare>::BalanceNode(std::unique_ptr<Node>& node) {
    if (!node) {
        return;
    }
    UpdateHeight(node.get());
    if (BalanceFactor(node.get()) > 1) {
        if (BalanceFactor(node->left.get()) < 0) {
            RotateLeft(node->left);
        }
        RotateRight(node);
    } else if (BalanceFactor(node.get()) < -1) {
        if (BalanceFactor(node->right.get()) > 0) {
            RotateRight(node->right);
        }
        RotateLeft(node);
    }
}

// --- Вставка и удаление ---
template <class T, class Compare>
bool AVLTreeBase<T, Compare>::InsertNode(std::unique_ptr<Node>& node, const T& value) {
    if (!node) {
        node = std::make_unique<Node>(value);
        return true;
    }
    bool added;
    if (compare(value, node->value)) {
        added = InsertNode(node->left, value);
    } else if (compare(node->value, value)) {
        added = InsertNode(node->right, value);
    } else {
        return false;
    }
    if (added) {
        BalanceNode(node);
    }
    return added;
}

template <class T, class Compare>
std::unique_ptr<typename AVLTreeBase<T, Compare>::Node>
AVLTreeBase<T, Compare>::DetachMinimum(std::unique_ptr<Node>& node) {
    if (!node->left) {
        std::unique_ptr<Node> minimum = std::move(node);
        node = std::move(minimum->right);
        return minimum;
    }
    std::unique_ptr<Node> minimum = DetachMinimum(node->left);
    BalanceNode(node);
    return minimum;
}

template <class T, class Compare>
template <class Probe>
bool AVLTreeBase<T, Compare>::EraseNode(std::unique_ptr<Node>& node, const Probe& value) {
    if (!node) {
        return false;
    }
    bool removed;
    if (compare(value, node->value)) {
        removed = EraseNode(node->left, value);
    } else if (compare(node->value, value)) {
        removed = EraseNode(node->right, value);
    } else {
        removed = true;
        if (!node->left) {
            node = std::move(node->right);
        } else if (!node->right) {
            node = std::move(node->left);
        } else {
            std::unique_ptr<Node> oldRoot = std::move(node);
            std::unique_ptr<Node> replacement = DetachMinimum(oldRoot->right);
            replacement->left = std::move(oldRoot->left);
            replacement->right = std::move(oldRoot->right);
            node = std::move(replacement);
        }
    }
    if (removed) {
        BalanceNode(node);
    }
    return removed;
}

// --- Копирование и поиск ---
template <class T, class Compare>
std::unique_ptr<typename AVLTreeBase<T, Compare>::Node> AVLTreeBase<T, Compare>::CopyNode(const Node* node) {
    if (!node) {
        return nullptr;
    }
    std::unique_ptr<Node> copy = std::make_unique<Node>(node->value);
    copy->height = node->height;
    copy->left = CopyNode(node->left.get());
    copy->right = CopyNode(node->right.get());
    return copy;
}

template <class T, class Compare>
std::size_t AVLTreeBase<T, Compare>::CountNodes(const Node* node) {
    if (!node) {
        return 0;
    }
    return 1 + CountNodes(node->left.get()) + CountNodes(node->right.get());
}

template <class T, class Compare>
const typename AVLTreeBase<T, Compare>::Node* AVLTreeBase<T, Compare>::FindIndex(const Node* node, int& index) {
    if (!node) {
        return nullptr;
    }
    const Node* found = FindIndex(node->left.get(), index);
    if (found) {
        return found;
    }
    if (index == 0) {
        return node;
    }
    --index;
    return FindIndex(node->right.get(), index);
}

template <class T, class Compare>
template <class Probe>
typename AVLTreeBase<T, Compare>::Node* AVLTreeBase<T, Compare>::FindNode(const Probe& value) const {
    compare(value, value);
    Node* current = root.get();
    while (current) {
        if (compare(value, current->value)) {
            current = current->left.get();
        } else if (compare(current->value, value)) {
            current = current->right.get();
        } else {
            return current;
        }
    }
    return nullptr;
}

template <class T, class Compare>
bool AVLTreeBase<T, Compare>::Equal(const T& first, const T& second) const {
    return !compare(first, second) && !compare(second, first);
}

template <class T, class Compare>
bool AVLTreeBase<T, Compare>::SameNodes(const Node* first, const Node* second) const {
    if (!first || !second) {
        return first == second;
    }
    return Equal(first->value, second->value) && SameNodes(first->left.get(), second->left.get()) &&
           SameNodes(first->right.get(), second->right.get());
}

// --- Обходы ---
template <class T, class Compare>
const char* AVLTreeBase<T, Compare>::GetSteps(TraversalOrder order) {
    switch (order) {
    case TraversalOrder::RootLeftRight:
        return "KLR";
    case TraversalOrder::RootRightLeft:
        return "KRL";
    case TraversalOrder::LeftRootRight:
        return "LKR";
    case TraversalOrder::LeftRightRoot:
        return "LRK";
    case TraversalOrder::RightRootLeft:
        return "RKL";
    case TraversalOrder::RightLeftRoot:
        return "RLK";
    default:
        throw std::invalid_argument("Invalid traversal order");
    }
}

template <class T, class Compare>
void AVLTreeBase<T, Compare>::Traverse(const Node* node, const char* steps, DynamicArray<T>& result) {
    if (!node) {
        return;
    }
    for (int i = 0; i < 3; ++i) {
        if (steps[i] == 'K') {
            result.PushBack(node->value);
        } else if (steps[i] == 'L') {
            Traverse(node->left.get(), steps, result);
        } else {
            Traverse(node->right.get(), steps, result);
        }
    }
}

template <class T, class Compare>
std::unique_ptr<typename AVLTreeBase<T, Compare>::Node>
AVLTreeBase<T, Compare>::Build(const DynamicArray<T>& values, std::size_t first, std::size_t last) {
    if (first == last) {
        return nullptr;
    }
    std::size_t middle = first + (last - first) / 2;
    std::unique_ptr<Node> node = std::make_unique<Node>(values[middle]);
    node->left = Build(values, first, middle);
    node->right = Build(values, middle + 1, last);
    UpdateHeight(node.get());
    return node;
}

// --- Конструкторы и присваивание ---
template <class T, class Compare>
AVLTreeBase<T, Compare>::AVLTreeBase(Compare compare) : compare(compare) {}

template <class T, class Compare>
AVLTreeBase<T, Compare>::AVLTreeBase(const AVLTreeBase<T, Compare>& other)
    : root(CopyNode(other.root.get())), size(other.size), compare(other.compare) {}

template <class T, class Compare>
AVLTreeBase<T, Compare>::AVLTreeBase(AVLTreeBase<T, Compare>&& other) : compare(other.compare) {
    ++*other.revision;
    root = std::move(other.root);
    size = other.size;
    other.size = 0;
}

template <class T, class Compare>
AVLTreeBase<T, Compare>& AVLTreeBase<T, Compare>::operator=(AVLTreeBase<T, Compare> other) {
    Swap(other);
    return *this;
}

template <class T, class Compare>
void AVLTreeBase<T, Compare>::Swap(AVLTreeBase<T, Compare>& other) {
    if (this == &other) {
        return;
    }
    ++*revision;
    ++*other.revision;
    root.swap(other.root);
    std::size_t oldSize = size;
    size = other.size;
    other.size = oldSize;
    Compare oldCompare = compare;
    compare = other.compare;
    other.compare = oldCompare;
}

// --- Интерфейсы LAB2 ---
template <class T, class Compare>
int AVLTreeBase<T, Compare>::GetLength() const {
    if (size > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::overflow_error("Tree is too large");
    }
    return static_cast<int>(size);
}

template <class T, class Compare>
const T& AVLTreeBase<T, Compare>::Get(int index) const {
    if (index < 0 || static_cast<std::size_t>(index) >= size) {
        throw std::out_of_range("Invalid tree index");
    }
    return FindIndex(root.get(), index)->value;
}

template <class T, class Compare>
AVLTreeBase<T, Compare>* AVLTreeBase<T, Compare>::CreateEmpty() const {
    return new AVLTreeBase<T, Compare>(compare);
}
template <class T, class Compare>
AVLTreeBase<T, Compare>* AVLTreeBase<T, Compare>::Clone() const {
    return new AVLTreeBase<T, Compare>(*this);
}
template <class T, class Compare>
IEnumerator<T>* AVLTreeBase<T, Compare>::GetEnumerator() const {
    return new TreeEnumerator(*this);
}
template <class T, class Compare>
std::size_t AVLTreeBase<T, Compare>::Size() const {
    return size;
}
template <class T, class Compare>
int AVLTreeBase<T, Compare>::GetHeight() const {
    return Height(root.get());
}
template <class T, class Compare>
bool AVLTreeBase<T, Compare>::IsBalanced() const {
    return CheckHeight(root.get()) >= 0;
}
template <class T, class Compare>
Compare AVLTreeBase<T, Compare>::GetComparator() const {
    return compare;
}

// --- Публичные операции ---
template <class T, class Compare>
void AVLTreeBase<T, Compare>::Insert(const T& value) {
    compare(value, value);
    if (InsertNode(root, value)) {
        ++size;
        ++*revision;
    }
}

template <class T, class Compare>
bool AVLTreeBase<T, Compare>::Contains(const T& value) const {
    return Find(value) != nullptr;
}

template <class T, class Compare>
const T* AVLTreeBase<T, Compare>::Find(const T& value) const {
    const Node* node = FindNode(value);
    return node ? &node->value : nullptr;
}

template <class T, class Compare>
template <class Visitor, class Probe>
void AVLTreeBase<T, Compare>::ForEachInRange(const Probe& lower, const Probe& upper, Visitor visit) const {
    if (compare(lower, upper)) {
        VisitRange(root.get(), lower, upper, visit);
    }
}

template <class T, class Compare>
template <class Probe, class Visitor>
void AVLTreeBase<T, Compare>::VisitRange(const Node* node, const Probe& lower, const Probe& upper,
                                     Visitor& visit) const {
    if (!node) {
        return;
    }
    if (compare(lower, node->value)) {
        VisitRange(node->left.get(), lower, upper, visit);
    }
    if (compare(node->value, upper)) {
        if (!compare(node->value, lower)) {
            visit(node->value);
        }
        VisitRange(node->right.get(), lower, upper, visit);
    }
}

template <class T, class Compare>
template <class Probe>
bool AVLTreeBase<T, Compare>::Erase(const Probe& value) {
    compare(value, value);
    if (!EraseNode(root, value)) {
        return false;
    }
    --size;
    ++*revision;
    return true;
}

template <class T, class Compare>
void AVLTreeBase<T, Compare>::Clear() {
    if (root) {
        ++*revision;
        root.reset();
        size = 0;
    }
}

template <class T, class Compare>
void AVLTreeBase<T, Compare>::Balance() {
    DynamicArray<T> values = Values();
    std::unique_ptr<Node> newRoot = Build(values, 0, values.Size());
    ++*revision;
    root = std::move(newRoot);
}

template <class T, class Compare>
DynamicArray<T> AVLTreeBase<T, Compare>::Values() const {
    return Values(TraversalOrder::LeftRootRight);
}

template <class T, class Compare>
DynamicArray<T> AVLTreeBase<T, Compare>::Values(TraversalOrder order) const {
    DynamicArray<T> result;
    result.Reserve(size);
    Traverse(root.get(), GetSteps(order), result);
    return result;
}

template <class T, class Compare>
AVLTreeBase<T, Compare> AVLTreeBase<T, Compare>::Subtree(const T& value) const {
    const Node* node = FindNode(value);
    if (!node) {
        throw std::out_of_range("Subtree root not found");
    }
    AVLTreeBase<T, Compare> result(compare);
    result.root = CopyNode(node);
    result.size = CountNodes(node);
    return result;
}

template <class T, class Compare>
bool AVLTreeBase<T, Compare>::ContainsSubtree(const AVLTreeBase<T, Compare>& other) const {
    if (!other.root) {
        return true;
    }
    return SameNodes(FindNode(other.root->value), other.root.get());
}

template <class T, class Compare>
template <class F>
AVLTreeBase<T, Compare> AVLTreeBase<T, Compare>::Map(F function) const {
    AVLTreeBase<T, Compare> result(compare);
    for (const T& value : Values()) {
        result.Insert(function(value));
    }
    return result;
}

template <class T, class Compare>
template <class P>
AVLTreeBase<T, Compare> AVLTreeBase<T, Compare>::Where(P predicate) const {
    AVLTreeBase<T, Compare> result(compare);
    for (const T& value : Values()) {
        if (predicate(value)) {
            result.Insert(value);
        }
    }
    return result;
}

template <class T, class Compare>
template <class U, class F>
U AVLTreeBase<T, Compare>::Reduce(U initial, F function) const {
    for (const T& value : Values()) {
        initial = function(value, initial);
    }
    return initial;
}

template <class T, class Compare>
AVLTreeBase<T, Compare> AVLTreeBase<T, Compare>::Merged(const AVLTreeBase<T, Compare>& other) const {
    AVLTreeBase<T, Compare> result(*this);
    for (const T& value : other.Values()) {
        result.Insert(value);
    }
    return result;
}

// --- Запись и чтение по фиксированному обходу ---
template <class T, class Compare>
void AVLTreeBase<T, Compare>::WriteNode(std::ostream& out, const Node* node) {
    if (!node) {
        out << "# ";
        return;
    }
    std::ostringstream value;
    value.imbue(std::locale::classic());
    value << std::setprecision(std::numeric_limits<double>::max_digits10) << node->value;
    if (!value) {
        throw std::runtime_error("Cannot serialize value");
    }
    out << "N ";
    WriteValue(out, value.str());
    WriteNode(out, node->left.get());
    WriteNode(out, node->right.get());
}

template <class T, class Compare>
std::unique_ptr<typename AVLTreeBase<T, Compare>::Node>
AVLTreeBase<T, Compare>::ReadNode(std::istream& in, const Compare& compare, const T* lower, const T* upper,
                              std::size_t& count, int depth) {
    char marker;
    if (!(in >> marker)) {
        throw std::invalid_argument("Unexpected end of tree");
    }
    if (marker == '#') {
        return nullptr;
    }
    if (marker != 'N' || depth > 64) {
        throw std::invalid_argument("Invalid node or tree depth");
    }
    std::string encoded = ReadValue(in);
    T value{};
    DecodeValue(encoded, value);
    compare(value, value);
    if ((lower && !compare(*lower, value)) || (upper && !compare(value, *upper))) {
        throw std::invalid_argument("Tree order violated");
    }
    std::unique_ptr<Node> node = std::make_unique<Node>(value);
    ++count;
    node->left = ReadNode(in, compare, lower, &node->value, count, depth + 1);
    node->right = ReadNode(in, compare, &node->value, upper, count, depth + 1);
    UpdateHeight(node.get());
    int difference = BalanceFactor(node.get());
    if (difference < -1 || difference > 1) {
        throw std::invalid_argument("Tree is not AVL-balanced");
    }
    return node;
}

template <class T, class Compare>
std::string AVLTreeBase<T, Compare>::Serialize() const {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    WriteNode(out, root.get());
    return out.str();
}

template <class T, class Compare>
AVLTreeBase<T, Compare> AVLTreeBase<T, Compare>::Deserialize(const std::string& text, Compare compare) {
    AVLTreeBase<T, Compare> result(compare);
    std::istringstream in(text);
    in.imbue(std::locale::classic());
    result.root = ReadNode(in, result.compare, nullptr, nullptr, result.size, 1);
    in >> std::ws;
    if (!in.eof()) {
        throw std::invalid_argument("Trailing data");
    }
    return result;
}

// --- Запись и чтение по выбранному обходу ---
template <class T, class Compare>
void AVLTreeBase<T, Compare>::WriteOrderedNode(std::ostream& out, const Node* node, const char* steps) {
    if (!node) {
        out << "# ";
        return;
    }
    out << "{ ";
    for (int i = 0; i < 3; ++i) {
        if (steps[i] == 'K') {
            std::ostringstream value;
            value.imbue(std::locale::classic());
            value << std::setprecision(std::numeric_limits<double>::max_digits10) << node->value;
            if (!value) {
                throw std::runtime_error("Cannot serialize value");
            }
            out << "N ";
            WriteValue(out, value.str());
        } else if (steps[i] == 'L') {
            WriteOrderedNode(out, node->left.get(), steps);
        } else {
            WriteOrderedNode(out, node->right.get(), steps);
        }
    }
    out << "} ";
}

template <class T, class Compare>
std::unique_ptr<typename AVLTreeBase<T, Compare>::Node>
AVLTreeBase<T, Compare>::ReadOrderedNode(std::istream& in, const char* steps, std::size_t& count, int depth) {
    char marker;
    if (!(in >> marker)) {
        throw std::invalid_argument("Unexpected end of tree");
    }
    if (marker == '#') {
        return nullptr;
    }
    if (marker != '{' || depth > 64) {
        throw std::invalid_argument("Invalid node or tree depth");
    }
    T value{};
    std::unique_ptr<Node> left, right;
    for (int i = 0; i < 3; ++i) {
        if (steps[i] == 'K') {
            if (!(in >> marker) || marker != 'N') {
                throw std::invalid_argument("Expected node value");
            }
            std::string encoded = ReadValue(in);
            DecodeValue(encoded, value);
        } else if (steps[i] == 'L') {
            left = ReadOrderedNode(in, steps, count, depth + 1);
        } else {
            right = ReadOrderedNode(in, steps, count, depth + 1);
        }
    }
    if (!(in >> marker) || marker != '}') {
        throw std::invalid_argument("Expected closing marker");
    }
    std::unique_ptr<Node> node = std::make_unique<Node>(value);
    node->left = std::move(left);
    node->right = std::move(right);
    ++count;
    UpdateHeight(node.get());
    int difference = BalanceFactor(node.get());
    if (difference < -1 || difference > 1) {
        throw std::invalid_argument("Tree is not AVL-balanced");
    }
    return node;
}

template <class T, class Compare>
void AVLTreeBase<T, Compare>::CheckOrder(const Node* node, const Compare& compare, const T* lower,
                                     const T* upper) {
    if (!node) {
        return;
    }
    compare(node->value, node->value);
    if ((lower && !compare(*lower, node->value)) || (upper && !compare(node->value, *upper))) {
        throw std::invalid_argument("Tree order violated");
    }
    CheckOrder(node->left.get(), compare, lower, &node->value);
    CheckOrder(node->right.get(), compare, &node->value, upper);
}

template <class T, class Compare>
std::string AVLTreeBase<T, Compare>::SerializeTraversal(TraversalOrder order) const {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "BT1 " << static_cast<int>(order) << ' ';
    WriteOrderedNode(out, root.get(), GetSteps(order));
    return out.str();
}

template <class T, class Compare>
AVLTreeBase<T, Compare> AVLTreeBase<T, Compare>::DeserializeTraversal(const std::string& text, TraversalOrder order,
                                                              Compare compare) {
    const char* steps = GetSteps(order);
    std::istringstream in(text);
    in.imbue(std::locale::classic());
    char first, second;
    int version, storedOrder;
    if (!(in >> first >> second >> version >> storedOrder) || first != 'B' || second != 'T' || version != 1 ||
        storedOrder != static_cast<int>(order)) {
        throw std::invalid_argument("Invalid format or traversal order");
    }
    AVLTreeBase<T, Compare> result(compare);
    result.root = ReadOrderedNode(in, steps, result.size, 1);
    in >> std::ws;
    if (!in.eof()) {
        throw std::invalid_argument("Trailing data");
    }
    CheckOrder(result.root.get(), result.compare, nullptr, nullptr);
    return result;
}

// --- Операторы ---
template <class T, class Compare>
bool AVLTreeBase<T, Compare>::operator==(const AVLTreeBase<T, Compare>& other) const {
    return SameNodes(root.get(), other.root.get());
}
template <class T, class Compare>
bool AVLTreeBase<T, Compare>::operator!=(const AVLTreeBase<T, Compare>& other) const {
    return !(*this == other);
}
template <class T, class Compare>
const T& AVLTreeBase<T, Compare>::operator[](int index) const {
    return Get(index);
}
template <class T, class Compare>
AVLTreeBase<T, Compare> AVLTreeBase<T, Compare>::operator+(const AVLTreeBase<T, Compare>& other) const {
    return Merged(other);
}

// --- Словарь на АВЛ-дереве ---
template <class Key, class Value, class Compare>
void AVLTree<Key, Value, Compare>::Build(int count, const typename Dictionary::KeyAt& keyAt,
                                         const Value& initial, const typename Dictionary::Accumulate& accumulate) {
    this->CheckBuild(count);
    try {
        for (int i = 0; i < count; ++i) {
            Key key = keyAt(i);
            if (!WithValue(key, [&](Value& value) { accumulate(value, i); })) {
                Value value(initial);
                accumulate(value, i);
                Add(key, value);
            }
        }
    } catch (...) {
        entries.Clear();
        throw;
    }
}

template <class Key, class Value, class Compare>
void AVLTree<Key, Value, Compare>::Remove(const Key& key) {
    if (!entries.Erase(key)) {
        throw std::out_of_range("Ключ отсутствует в словаре");
    }
}

template <class Key, class Value, class Compare>
const Value* AVLTree<Key, Value, Compare>::Find(const Key& key) const {
    const auto* node = entries.FindNode(key);
    return node ? &node->value.value : nullptr;
}

template <class Key, class Value, class Compare>
bool AVLTree<Key, Value, Compare>::WithValue(const Key& key, const typename Dictionary::ValueAction& action) {
    auto* node = entries.FindNode(key);
    if (!node) {
        return false;
    }
    action(node->value.value);
    return true;
}

template <class Key, class Value, class Compare>
void AVLTree<Key, Value, Compare>::ForEachInRange(const Key& lower, const Key& upper,
                                                 const typename Dictionary::RangeVisitor& visit) const {
    entries.ForEachInRange(lower, upper, [&visit](const Entry& entry) {
        visit(entry.key, entry.value);
    });
}

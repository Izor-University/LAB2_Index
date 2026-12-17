#ifndef AVL_TREE_HPP
#define AVL_TREE_HPP

#include "Comparators.hpp"
#include "DynamicArray.hpp"
#include "DictionaryBase.hpp"
#include "IEnumerable.hpp"
#include "MyStack.hpp"
#include <string>
#include "Serialization.hpp"
#include <iomanip>
#include <limits>
#include <memory>
#include <utility>

// К — корень, Л — левое поддерево, П — правое поддерево.
enum class TraversalOrder {
    RootLeftRight = 1,
    RootRightLeft,
    LeftRootRight,
    LeftRightRoot,
    RightRootLeft,
    RightLeftRoot
};

template <class T, class Compare = Less<T>>
class AVLTreeBase : public ICollection<T>, public IEnumerable<T> {
private:
    // Словарь может изменять значение найденной пары, сохраняя её ключ.
    template <class Key, class Value, class Order>
    friend class AVLTree;

    // --- Внутренняя структура узла ---
    struct Node {
        T value;
        int height;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
        explicit Node(const T& value) : value(value), height(1) {}
    };

    std::shared_ptr<std::size_t> revision = std::make_shared<std::size_t>(0);
    std::unique_ptr<Node> root;
    std::size_t size = 0;
    Compare compare;

    // --- Вспомогательные методы ---
    static int Height(const Node* node);
    static void UpdateHeight(Node* node);
    static int BalanceFactor(const Node* node);
    static int CheckHeight(const Node* node);
    static void RotateLeft(std::unique_ptr<Node>& node);
    static void RotateRight(std::unique_ptr<Node>& node);
    static void BalanceNode(std::unique_ptr<Node>& node);
    bool InsertNode(std::unique_ptr<Node>& node, const T& value);
    template <class Probe>
    bool EraseNode(std::unique_ptr<Node>& node, const Probe& value);
    static std::unique_ptr<Node> DetachMinimum(std::unique_ptr<Node>& node);
    static std::unique_ptr<Node> CopyNode(const Node* node);
    static std::size_t CountNodes(const Node* node);
    static const Node* FindIndex(const Node* node, int& index);
    // Поиск по ключу не требует создавать фиктивное значение пары.
    template <class Probe>
    Node* FindNode(const Probe& value) const;
    template <class Probe, class Visitor>
    void VisitRange(const Node* node, const Probe& lower, const Probe& upper, Visitor& visit) const;
    bool Equal(const T& first, const T& second) const;
    bool SameNodes(const Node* first, const Node* second) const;
    static const char* GetSteps(TraversalOrder order);
    static void Traverse(const Node* node, const char* steps, DynamicArray<T>& result);
    static std::unique_ptr<Node> Build(const DynamicArray<T>& values, std::size_t first, std::size_t last);
    static void WriteNode(std::ostream& out, const Node* node);
    static std::unique_ptr<Node> ReadNode(std::istream& in, const Compare& compare, const T* lower,
                                          const T* upper, std::size_t& count, int depth);
    static void WriteOrderedNode(std::ostream& out, const Node* node, const char* steps);
    static std::unique_ptr<Node> ReadOrderedNode(std::istream& in, const char* steps, std::size_t& count,
                                                 int depth);
    static void CheckOrder(const Node* node, const Compare& compare, const T* lower, const T* upper);

public:
    // --- Перечислитель дерева по симметричному обходу ---
    class TreeEnumerator : public IEnumerator<T> {
    private:
        const AVLTreeBase<T, Compare>* tree;
        std::weak_ptr<std::size_t> revision;
        std::size_t expectedRevision;
        MyStack<const Node*> pending;
        const Node* next;
        const Node* current;

        void Validate() const {
            std::shared_ptr<std::size_t> state = revision.lock();
            if (!state || *state != expectedRevision) {
                throw std::logic_error("Tree was changed or destroyed during enumeration");
            }
        }

    public:
        explicit TreeEnumerator(const AVLTreeBase<T, Compare>& tree)
            : tree(&tree), revision(tree.revision), expectedRevision(*tree.revision), next(tree.root.get()),
              current(nullptr) {}
        bool MoveNext() override {
            Validate();
            while (next) {
                pending.Push(next);
                next = next->left.get();
            }
            if (pending.IsEmpty()) {
                current = nullptr;
                return false;
            }
            current = pending.Top();
            pending.Pop();
            next = current->right.get();
            return true;
        }
        const T& GetCurrent() const override {
            Validate();
            if (!current) {
                throw std::out_of_range("Enumerator has no current element");
            }
            return current->value;
        }
        void Reset() override {
            Validate();
            pending = MyStack<const Node*>();
            next = tree->root.get();
            current = nullptr;
        }
    };

    // --- Конструкторы и присваивание ---
    explicit AVLTreeBase(Compare compare = Compare());
    AVLTreeBase(const AVLTreeBase<T, Compare>& other);
    AVLTreeBase(AVLTreeBase<T, Compare>&& other);
    AVLTreeBase<T, Compare>& operator=(AVLTreeBase<T, Compare> other);
    void Swap(AVLTreeBase<T, Compare>& other);

    // --- Интерфейсы LAB2 и декомпозиция ---
    int GetLength() const override;
    const T& Get(int index) const override;
    AVLTreeBase<T, Compare>* CreateEmpty() const override;
    AVLTreeBase<T, Compare>* Clone() const override;
    IEnumerator<T>* GetEnumerator() const override;
    std::size_t Size() const;
    int GetHeight() const;
    bool IsBalanced() const;
    Compare GetComparator() const;

    // --- Базовые операции ---
    void Insert(const T& value);
    bool Contains(const T& value) const;
    const T* Find(const T& value) const;
    // Обходит значения из полуоткрытого диапазона [lower, upper) по возрастанию.
    template <class Visitor, class Probe = T>
    void ForEachInRange(const Probe& lower, const Probe& upper, Visitor visit) const;
    template <class Probe = T>
    bool Erase(const Probe& value);
    void Clear();
    void Balance();

    // --- Обходы, поддеревья и функциональные операции ---
    DynamicArray<T> Values() const;
    DynamicArray<T> Values(TraversalOrder order) const;
    AVLTreeBase<T, Compare> Subtree(const T& value) const;
    bool ContainsSubtree(const AVLTreeBase<T, Compare>& other) const;
    template <class F>
    AVLTreeBase<T, Compare> Map(F function) const;
    template <class P>
    AVLTreeBase<T, Compare> Where(P predicate) const;
    template <class U, class F>
    U Reduce(U initial, F function) const;
    AVLTreeBase<T, Compare> Merged(const AVLTreeBase<T, Compare>& other) const;

    // --- Сохранение и операторы ---
    std::string Serialize() const;
    static AVLTreeBase<T, Compare> Deserialize(const std::string& text, Compare compare = Compare());
    std::string SerializeTraversal(TraversalOrder order) const;
    static AVLTreeBase<T, Compare> DeserializeTraversal(const std::string& text, TraversalOrder order,
                                                    Compare compare = Compare());
    bool operator==(const AVLTreeBase<T, Compare>& other) const;
    bool operator!=(const AVLTreeBase<T, Compare>& other) const;
    const T& operator[](int index) const;
    AVLTreeBase<T, Compare> operator+(const AVLTreeBase<T, Compare>& other) const;
    friend std::ostream& operator<<(std::ostream& out, const AVLTreeBase<T, Compare>& tree) {
        out << "{ ";
        for (const T& value : tree.Values()) {
            out << value << ' ';
        }
        return out << '}';
    }
};

// Словарь хранит пары в порядке ключей. Значение не участвует в сравнении.
template <class Key, class Value, class Compare = Less<Key>>
class AVLTree : public DictionaryBase<Key, Value> {
    using Dictionary = DictionaryBase<Key, Value>;
public:
    using typename Dictionary::Entry;

private:
    struct EntryCompare {
        Compare compare;

        bool operator()(const Entry& a, const Entry& b) const { return compare(a.key, b.key); }
        bool operator()(const Key& a, const Entry& b) const { return compare(a, b.key); }
        bool operator()(const Entry& a, const Key& b) const { return compare(a.key, b); }
        bool operator()(const Key& a, const Key& b) const { return compare(a, b); }
    };

    AVLTreeBase<Entry, EntryCompare> entries;

public:
    explicit AVLTree(Compare compare = Compare()) : entries(EntryCompare{std::move(compare)}) {}

    int GetLength() const override { return entries.GetLength(); }
    int GetCapacity() const override { return std::numeric_limits<int>::max(); }
    const Entry& Get(int index) const override { return entries.Get(index); }
    AVLTree* CreateEmpty() const override { return new AVLTree(entries.GetComparator().compare); }
    AVLTree* Clone() const override { return new AVLTree(*this); }
    int GetHeight() const { return entries.GetHeight(); }
    bool IsBalanced() const { return entries.IsBalanced(); }

    void Build(int count, const typename Dictionary::KeyAt& keyAt, const Value& initial,
               const typename Dictionary::Accumulate& accumulate) override;
    void Add(const Key& key, const Value& value) override { entries.Insert({key, value}); }
    void Remove(const Key& key) override;
    const Value* Find(const Key& key) const override;
    bool WithValue(const Key& key, const typename Dictionary::ValueAction& action) override;
    void ForEachInRange(const Key& lower, const Key& upper,
                        const typename Dictionary::RangeVisitor& visit) const override;
};

#include "AVLTree.tpp"
#endif // AVL_TREE_HPP

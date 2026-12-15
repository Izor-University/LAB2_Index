#ifndef AVL_TREE_HPP
#define AVL_TREE_HPP

#include "Comparators.hpp"
#include "DynamicArray.hpp"
#include "ICollection.hpp"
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
class AVLTree : public ICollection<T>, public IEnumerable<T> {
private:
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
    bool EraseNode(std::unique_ptr<Node>& node, const T& value);
    static std::unique_ptr<Node> DetachMinimum(std::unique_ptr<Node>& node);
    static std::unique_ptr<Node> CopyNode(const Node* node);
    static std::size_t CountNodes(const Node* node);
    static const Node* FindIndex(const Node* node, int& index);
    const Node* FindNode(const T& value) const;
    template <class Visitor>
    void VisitRange(const Node* node, const T& lower, const T& upper, Visitor& visit) const;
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
        const AVLTree<T, Compare>* tree;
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
        explicit TreeEnumerator(const AVLTree<T, Compare>& tree)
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
    explicit AVLTree(Compare compare = Compare());
    AVLTree(const AVLTree<T, Compare>& other);
    AVLTree(AVLTree<T, Compare>&& other);
    AVLTree<T, Compare>& operator=(AVLTree<T, Compare> other);
    void Swap(AVLTree<T, Compare>& other);

    // --- Интерфейсы LAB2 и декомпозиция ---
    int GetLength() const override;
    const T& Get(int index) const override;
    AVLTree<T, Compare>* CreateEmpty() const override;
    AVLTree<T, Compare>* Clone() const override;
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
    template <class Visitor>
    void ForEachInRange(const T& lower, const T& upper, Visitor visit) const;
    bool Erase(const T& value);
    void Clear();
    void Balance();

    // --- Обходы, поддеревья и функциональные операции ---
    DynamicArray<T> Values() const;
    DynamicArray<T> Values(TraversalOrder order) const;
    AVLTree<T, Compare> Subtree(const T& value) const;
    bool ContainsSubtree(const AVLTree<T, Compare>& other) const;
    template <class F>
    AVLTree<T, Compare> Map(F function) const;
    template <class P>
    AVLTree<T, Compare> Where(P predicate) const;
    template <class U, class F>
    U Reduce(U initial, F function) const;
    AVLTree<T, Compare> Merged(const AVLTree<T, Compare>& other) const;

    // --- Сохранение и операторы ---
    std::string Serialize() const;
    static AVLTree<T, Compare> Deserialize(const std::string& text, Compare compare = Compare());
    std::string SerializeTraversal(TraversalOrder order) const;
    static AVLTree<T, Compare> DeserializeTraversal(const std::string& text, TraversalOrder order,
                                                    Compare compare = Compare());
    bool operator==(const AVLTree<T, Compare>& other) const;
    bool operator!=(const AVLTree<T, Compare>& other) const;
    const T& operator[](int index) const;
    AVLTree<T, Compare> operator+(const AVLTree<T, Compare>& other) const;
    friend std::ostream& operator<<(std::ostream& out, const AVLTree<T, Compare>& tree) {
        out << "{ ";
        for (const T& value : tree.Values()) {
            out << value << ' ';
        }
        return out << '}';
    }
};

#include "AVLTree.tpp"
#endif // AVL_TREE_HPP

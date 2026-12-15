#include "Window.hpp"

QWidget* Window::IndexPage() {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(22, 20, 22, 20);
    auto* tools = new QHBoxLayout;
    structure->addItems({"АВЛ-дерево", "Отсортированный массив"});
    key->setRange(1, INT_MAX / 10000);
    auto* find = Button("Найти ключ", "primary");
    tools->addWidget(Heading("Индекс по году рождения"));
    tools->addStretch();
    tools->addWidget(structure);
    tools->addWidget(key);
    tools->addWidget(find);
    layout->addLayout(tools);
    layout->addWidget(stats);
    tree->setHeaderLabels({"Год рождения", "Студентов", "Расположение"});
    tree->header()->setSectionResizeMode(QHeaderView::Stretch);
    tree->setAlternatingRowColors(true);
    tree->setIndentation(38);
    tree->setUniformRowHeights(true);
    layout->addWidget(tree);
    auto* footer = new QHBoxLayout;
    path->setObjectName("summary");
    path->setWordWrap(true);
    footer->addWidget(path, 1);
    showGroup->setObjectName("primary");
    footer->addWidget(showGroup);
    layout->addLayout(footer);
    connect(structure, &QComboBox::currentIndexChanged, this, &Window::BuildTree);
    connect(find, &QPushButton::clicked, this, [this] { ShowPath(key->value()); });
    connect(tree, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* item) {
        if (item) ShowPath(item->text(0).toInt());
    });
    connect(showGroup, &QPushButton::clicked, this, [this] {
        method->setCurrentIndex(structure->currentIndex());
        int value = tree->currentItem()->text(0).toInt();
        ChooseYears(value, value);
    });
    return page;
}

void Window::BuildTree() {
    QSignalBlocker block(tree);
    tree->clear();
    const auto& groups = model.Years();
    bool sorted = structure->currentIndex() == 1;
    tree->setRootIsDecorated(!sorted);
    stats->setText(QString("Различных ключей   %1     •     ").arg(groups.size()) +
                   (sorted ? "Двоичный поиск первой позиции с ключом не меньше заданного"
                           : QString("Высота дерева   %1").arg(model.Height())));
    // Группы уже упорядочены по году. Для дерева меняется только родитель строки.
    QList<QTreeWidgetItem*> items;
    for (const YearGroup& group : groups) {
        items.append(new QTreeWidgetItem({QString::number(group.year), QString::number(group.count)}));
    }
    for (int i = 0; i < items.size(); ++i) {
        int parent = groups[i].parent;
        if (sorted || parent < 0) {
            tree->addTopLevelItem(items[i]);
            items[i]->setText(2, sorted ? QString("Ячейка [ %1 ]").arg(i) : "Корень");
        } else {
            items[parent]->addChild(items[i]);
            QString side = groups[parent].left == i ? "Слева от " : "Справа от ";
            items[i]->setText(2, side + QString::number(groups[parent].year));
        }
    }
    tree->expandAll();
    ShowPath(key->value());
}

void Window::ShowPath(int value) {
    QSignalBlocker block(tree);
    key->setValue(value);
    QStringList steps;
    for (int index : model.Trace(value, structure->currentIndex() == 1)) {
        steps << QString::number(model.Years()[index].year);
    }
    auto matches = tree->findItems(QString::number(value), Qt::MatchExactly | Qt::MatchRecursive);
    auto* item = matches.isEmpty() ? nullptr : matches.first();
    tree->setCurrentItem(item);
    if (item) tree->scrollToItem(item);
    showGroup->setEnabled(item != nullptr);
    QString status = item ? "Путь поиска    " : "Ключ не найден    ";
    path->setText(model.Years().empty() ? "Набор пуст" : status + steps.join("   →   "));
}

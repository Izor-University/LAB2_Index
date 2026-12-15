#include "Window.hpp"

// Представление запрашивает только видимые ячейки. Копировать весь набор в таблицу не нужно.
class StudentTable : public QAbstractTableModel {
    const GuiModel& model;
    const QStringList titles{"Позиция", "ID", "Студент", "Дата рождения", "Группа"};

public:
    StudentTable(const GuiModel& data, QObject* parent) : QAbstractTableModel(parent), model(data) {}

    int rowCount(const QModelIndex&) const override { return model.Count(); }
    int columnCount(const QModelIndex&) const override { return titles.size(); }

    QVariant headerData(int i, Qt::Orientation direction, int role) const override {
        if (direction == Qt::Horizontal && role == Qt::DisplayRole) return titles.at(i);
        return {};
    }

    QVariant data(const QModelIndex& index, int role) const override {
        if (!index.isValid()) return {};
        if (role == Qt::TextAlignmentRole && index.column() != 2) return int(Qt::AlignCenter);
        if (role != Qt::DisplayRole && role != Qt::ToolTipRole) return {};

        int position = model.Position(index.row());
        const Student& s = model.Records()[position];
        int date = s.GetBirthDate();
        switch (index.column()) {
        case 0:
            return position;
        case 1:
            return s.GetID();
        case 2:
            return QString::fromStdString(s.GetLastName() + " " + s.GetFirstName() + " " + s.GetMiddleName());
        case 3:
            return QDate(date / 10000, date / 100 % 100, date % 100).toString("dd.MM.yyyy");
        case 4:
            return QString::fromStdString(s.GetGroup());
        }
        return {};
    }

    void Refresh() {
        beginResetModel();
        endResetModel();
    }
};

QWidget* Window::StudentsPage() {
    auto* page = new QWidget;
    auto* layout = new QHBoxLayout(page);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(22);
    auto* left = new QVBoxLayout;
    left->setSpacing(10);
    auto* actions = new QHBoxLayout;
    actions->setSpacing(8);
    auto* generate = Button("Сгенерировать");
    auto* create = Button("+  Добавить", "primary");
    auto* edit = Button("Изменить");
    auto* remove = Button("Удалить", "danger");
    actions->addWidget(Heading("Студенты"));
    actions->addStretch();
    actions->addWidget(generate);
    actions->addWidget(create);
    left->addLayout(actions);
    result->setObjectName("summary");
    result->setTextFormat(Qt::PlainText);
    result->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    left->addWidget(result);
    rows = new StudentTable(model, table);
    table->setModel(rows);
    table->setMinimumWidth(604);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(40);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table->setColumnWidth(0, 92);
    table->setColumnWidth(1, 88);
    table->setColumnWidth(3, 145);
    left->addWidget(table);
    auto* footer = new QHBoxLayout;
    footer->setSpacing(8);
    footer->addWidget(new QLabel("Двойной щелчок открывает карточку"), 1);
    footer->addWidget(edit);
    footer->addWidget(remove);
    left->addLayout(footer);
    layout->addLayout(left, 1);

    auto* filters = new QWidget;
    filters->setObjectName("filters");
    auto* right = new QVBoxLayout(filters);
    right->setContentsMargins(0, 0, 4, 0);
    right->setSpacing(6);
    histogram->setVerticalSpacing(3);
    histogram->setHorizontalSpacing(10);
    auto* form = new QFormLayout;
    form->setSpacing(6);
    method->addItems({"АВЛ-дерево", "Массив"});
    kind->addItems({"Год", "Год + фамилия", "Диапазон"});
    for (auto* field : {year, until}) field->setRange(1, INT_MAX / 10000);
    surname->setPlaceholderText("С учётом регистра");
    form->addRow("Индекс", method);
    form->addRow("Запрос", kind);
    form->addRow("Год", year);
    form->addRow("Фамилия", surname);
    form->addRow("До года", until);
    form->setRowVisible(surname, false);
    form->setRowVisible(until, false);
    auto* find = Button("Найти", "primary");
    auto* clear = Button("Сбросить");
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(find, 1);
    buttons->addWidget(clear);
    auto* heading = Heading("Поиск по индексу");
    right->addWidget(heading);
    right->addLayout(form);
    right->addLayout(buttons);
    right->addSpacing(6);
    right->addWidget(Heading("Годы рождения"));
    right->addWidget(new QLabel("Выберите год для поиска"));
    right->addLayout(histogram);
    right->addStretch();
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(filters);
    scroll->setFixedWidth(316);
    layout->addWidget(scroll);

    connect(kind, &QComboBox::currentIndexChanged, this, [=](int i) {
        form->setRowVisible(surname, i == 1);
        form->setRowVisible(until, i == 2);
        if (i == 2) until->setValue(year->value());
    });
    connect(find, &QPushButton::clicked, this, &Window::Search);
    connect(surname, &QLineEdit::returnPressed, this, &Window::Search);
    connect(clear, &QPushButton::clicked, this, [this] {
        model.ClearSearch();
        DisplayRows("");
    });
    connect(generate, &QPushButton::clicked, this, &Window::Generate);
    connect(create, &QPushButton::clicked, this, [this] { Edit(-1); });
    connect(remove, &QPushButton::clicked, this, &Window::Remove);
    connect(edit, &QPushButton::clicked, this, [this] { Edit(model.Position(table->currentIndex().row())); });
    connect(table, &QTableView::doubleClicked, this,
            [this](const QModelIndex& i) { Edit(model.Position(i.row())); });
    auto enable = [=] {
        bool selected = table->selectionModel()->hasSelection();
        edit->setEnabled(selected);
        remove->setEnabled(selected);
    };
    connect(table->selectionModel(), &QItemSelectionModel::selectionChanged, this, enable);
    connect(table->model(), &QAbstractItemModel::modelReset, this, enable);
    enable();
    return page;
}

void Window::DisplayRows(const QString& caption) {
    rows->Refresh();
    table->scrollToTop();
    QString text = model.Filtered() ? QString("Найдено %1 из %2   •   %3   •   Проверено")
                                          .arg(model.Count())
                                          .arg(model.Records().GetSize())
                                          .arg(caption)
                                    : QString("Всего записей  %1").arg(model.Count());
    result->setText(text);
    result->setToolTip(text);
}

void Window::Search() {
    Query query{QueryKind::Year, year->value(), until->value(), {}};
    QString label = year->text();
    if (kind->currentIndex() == 1) {
        query.kind = QueryKind::YearAndSurname;
        query.surname = surname->text().trimmed().toStdString();
        label += " / " + surname->text().trimmed();
    } else if (kind->currentIndex() == 2) {
        query.kind = QueryKind::YearRange;
        label += "–" + until->text();
    }
    try {
        model.Find(query, method->currentIndex() == 1);
        DisplayRows(method->currentText() + "   •   " + label);
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Проверьте запрос", QString::fromUtf8(e.what()));
    }
}

void Window::ChooseYears(int first, int last) {
    tabs->setCurrentIndex(0);
    year->setValue(first);
    kind->setCurrentIndex(first == last ? 0 : 2);
    until->setValue(last);
    Search();
}

void Window::DrawHistogram() {
    while (histogram->count()) {
        auto* item = histogram->takeAt(0);
        item->widget()->deleteLater();
        delete item;
    }
    const auto& groups = model.Years();
    int n = groups.size();
    int bins = std::min(n, 7);
    QList<QProgressBar*> bars;
    int peak = 0;
    for (int i = 0; i < bins; ++i) {
        int begin = i * n / bins, end = (i + 1) * n / bins;
        int first = groups[begin].year, last = groups[end - 1].year;
        int count = 0;
        for (int j = begin; j < end; ++j) count += groups[j].count;
        peak = std::max(peak, count);
        QString text = QString::number(first);
        if (last != first) text += "–" + QString::number(last);
        auto* button = Button(text, "year");
        auto* bar = new QProgressBar;
        bars << bar;
        bar->setTextVisible(false);
        bar->setRange(0, model.Records().GetSize());
        bar->setValue(count);
        histogram->addWidget(button, i, 0);
        histogram->addWidget(bar, i, 1);
        histogram->addWidget(new QLabel(QString::number(count)), i, 2);
        connect(button, &QPushButton::clicked, this, [=] { ChooseYears(first, last); });
    }
    for (auto* bar : bars) bar->setMaximum(peak);
    histogram->setColumnStretch(1, 1);
}

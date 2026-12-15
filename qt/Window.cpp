#include "Window.hpp"
#include <sstream>

QLabel* Heading(const QString& text) {
    auto* label = new QLabel(text);
    label->setObjectName("heading");
    return label;
}

QPushButton* Button(const QString& text, const QString& style) {
    auto* button = new QPushButton(text);
    button->setObjectName(style);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

Window::Window() {
    setWindowTitle("IndexLab  •  Qt");
    setObjectName("window");
    resize(1160, 760);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 12, 20, 16);
    layout->setSpacing(8);
    auto* header = new QHBoxLayout;
    auto* title = Heading("IndexLab");
    title->setObjectName("logo");
    auto* open = Button("Открыть");
    auto* save = Button("Сохранить набор");
    dataset->setTextFormat(Qt::PlainText);
    dataset->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    header->addWidget(title);
    header->addSpacing(16);
    header->addWidget(dataset, 1);
    header->addWidget(open);
    header->addWidget(save);
    layout->addLayout(header);
    layout->addWidget(tabs);
    tabs->addTab(StudentsPage(), "Студенты");
    tabs->addTab(IndexPage(), "Индексы");
    tabs->addTab(ComparisonPage(), "Сравнение");
    connect(open, &QPushButton::clicked, this, &Window::Open);
    connect(save, &QPushButton::clicked, this, &Window::Save);
    model.Replace(DemoStudents());
    Refresh(false);
}

void Window::Refresh(bool modified) {
    changed = modified;
    dataset->setText(source + (changed ? "   •   Есть изменения" : ""));
    tabs->setCurrentIndex(0);
    kind->setCurrentIndex(0);
    int root = model.Root() < 0 ? 2003 : model.Years()[model.Root()].year;
    year->setValue(root);
    until->setValue(root);
    key->setValue(root);
    surname->clear();
    DisplayRows("");
    DrawHistogram();
    BuildTree();
}

bool Window::CanReplace() {
    return !changed ||
           QMessageBox::question(this, "IndexLab", "Продолжить без сохранения изменений?",
                                 QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
}

void Window::closeEvent(QCloseEvent* event) {
    if (!CanReplace()) event->ignore();
}

void Window::Open() {
    QString name = QFileDialog::getOpenFileName(this, "Открыть набор", {}, "Студенты (*.txt);;Все файлы (*)");
    if (name.isEmpty() || !CanReplace()) return;
    try {
        QFile file(name);
        if (!file.open(QIODevice::ReadOnly)) throw std::runtime_error("Не удалось открыть файл.");
        QByteArray bytes = file.readAll();
        if (file.error() != QFile::NoError || !bytes.isValidUtf8() || bytes.contains('\0'))
            throw std::runtime_error("Проверьте содержимое и кодировку UTF-8.");
        std::istringstream input(bytes.toStdString());
        model.Replace(ReadStudents(input));
        source = QFileInfo(name).fileName();
        Refresh(false);
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка чтения", QString::fromUtf8(e.what()));
    }
}

QString WriteFile(QWidget* parent, const QString& name, const QString& filter, const std::string& data) {
    QString target = QFileDialog::getSaveFileName(parent, "Сохранить", name, filter);
    if (target.isEmpty()) return {};
    QSaveFile file(target);
    if (!file.open(QIODevice::WriteOnly) || file.write(data.data(), data.size()) != qint64(data.size()) ||
        !file.commit()) {
        QMessageBox::warning(parent, "Ошибка записи", file.errorString());
        return {};
    }
    return QFileInfo(target).fileName();
}

void Window::Save() {
    try {
        std::ostringstream output;
        WriteStudents(output, model.Records());
        QString name = WriteFile(this, "students.txt", "Студенты (*.txt)", output.str());
        if (!name.isEmpty()) {
            source = name;
            changed = false;
            dataset->setText(source + "   •   Сохранено");
        }
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка записи", QString::fromUtf8(e.what()));
    }
}

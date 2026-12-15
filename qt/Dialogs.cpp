#include "Window.hpp"

static void AddButtons(QDialog& dialog, QFormLayout& form, const QString& text) {
    auto* buttons = new QDialogButtonBox;
    buttons->addButton(text, QDialogButtonBox::AcceptRole)->setObjectName("primary");
    buttons->addButton("Отмена", QDialogButtonBox::RejectRole);
    form.addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
}

void Window::Edit(int position) {
    QDialog dialog(this);
    dialog.setWindowTitle(position < 0 ? "Новый студент" : "Карточка студента");
    dialog.setMinimumWidth(440);
    QFormLayout form(&dialog);
    QSpinBox id;
    QLineEdit last, first, middle, group;
    QDateEdit birth;
    id.setRange(0, INT_MAX);
    birth.setDisplayFormat("dd.MM.yyyy");
    birth.setCalendarPopup(true);
    birth.setDateRange(QDate(1, 1, 1), QDate(9999, 12, 31));
    birth.setDate(QDate(2003, 1, 1));
    if (position >= 0) {
        const auto& s = model.Records()[position];
        int date = s.GetBirthDate();
        if (date / 10000 > 9999) {
            QMessageBox::warning(this, "Дата", "Карточка поддерживает годы с 1 по 9999.");
            return;
        }
        id.setValue(s.GetID());
        last.setText(QString::fromStdString(s.GetLastName()));
        first.setText(QString::fromStdString(s.GetFirstName()));
        middle.setText(QString::fromStdString(s.GetMiddleName()));
        group.setText(QString::fromStdString(s.GetGroup()));
        birth.setDate(QDate(date / 10000, date / 100 % 100, date % 100));
    } else {
        int next = 1;
        for (const Student& s : model.Records()) {
            if (s.GetID() < INT_MAX) next = std::max(next, s.GetID() + 1);
        }
        id.setValue(next);
    }
    form.addRow("Фамилия", &last);
    form.addRow("Имя", &first);
    form.addRow("Отчество", &middle);
    form.addRow("Дата рождения", &birth);
    form.addRow("Группа", &group);
    form.addRow("ID", &id);
    AddButtons(dialog, form, "Сохранить");
    while (dialog.exec() == QDialog::Accepted) {
        try {
            if (first.text().trimmed().isEmpty() || last.text().trimmed().isEmpty())
                throw std::invalid_argument("Введите имя и фамилию.");
            QDate date = birth.date();
            Student student(id.value(), first.text().trimmed().toStdString(),
                            middle.text().trimmed().toStdString(), last.text().trimmed().toStdString(),
                            date.year() * 10000 + date.month() * 100 + date.day(),
                            group.text().trimmed().toStdString());
            model.Change(position, student);
            Refresh(true);
            table->selectRow(position < 0 ? model.Count() - 1 : position);
            return;
        } catch (const std::exception& e) {
            QMessageBox::warning(this, "Проверьте поля", QString::fromUtf8(e.what()));
        }
    }
}

void Window::Remove() {
    int row = table->currentIndex().row();
    if (row < 0) return;
    int position = model.Position(row);
    QString question = QString("Удалить студента с ID %1?").arg(model.Records()[position].GetID());
    if (QMessageBox::question(this, "Удаление", question, QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) == QMessageBox::Yes) {
        model.Remove(position);
        Refresh(true);
        if (model.Count()) table->selectRow(std::min(position, model.Count() - 1));
    }
}

void Window::Generate() {
    QDialog dialog(this);
    dialog.setWindowTitle("Создать набор");
    QFormLayout form(&dialog);
    QSpinBox size, seed;
    QComboBox order;
    size.setRange(0, 100000);
    size.setValue(1000);
    seed.setRange(0, INT_MAX);
    seed.setValue(42);
    order.addItems({"По возрастанию", "По убыванию", "Случайный"});
    order.setCurrentIndex(2);
    form.addRow(new QLabel("Набор заменит текущий. Для пустого списка укажите 0."));
    form.addRow("Студентов", &size);
    form.addRow("Начальное число", &seed);
    form.addRow("Порядок", &order);
    AddButtons(dialog, form, "Создать");
    if (dialog.exec() != QDialog::Accepted || !CanReplace()) return;
    model.Replace(
        GenerateStudents(size.value(), seed.value(), static_cast<InputOrder>(order.currentIndex())));
    source = "Сгенерированный набор";
    Refresh(true);
}

#pragma once
#include "GuiModel.hpp"
#include <QtWidgets>

class StudentTable;

class Window : public QWidget {
public:
    Window();

private:
    GuiModel model;
    bool changed = false;
    QString source = "Демонстрационный набор";
    QTabWidget* tabs = new QTabWidget;
    QLabel* dataset = new QLabel;

    StudentTable* rows = nullptr;
    QTableView* table = new QTableView;
    QLabel* result = new QLabel;
    QComboBox* method = new QComboBox;
    QComboBox* kind = new QComboBox;
    QSpinBox* year = new QSpinBox;
    QSpinBox* until = new QSpinBox;
    QLineEdit* surname = new QLineEdit;
    QGridLayout* histogram = new QGridLayout;

    QTreeWidget* tree = new QTreeWidget;
    QComboBox* structure = new QComboBox;
    QLabel* path = new QLabel;
    QLabel* stats = new QLabel;
    QSpinBox* key = new QSpinBox;
    QPushButton* showGroup = new QPushButton("Показать студентов");

    QWidget* StudentsPage();
    QWidget* IndexPage();
    QWidget* ComparisonPage();

    void Refresh(bool modified);
    void Open();
    void Save();
    bool CanReplace();
    void closeEvent(QCloseEvent* event) override;
    void Edit(int position);
    void Remove();
    void Generate();
    void Search();
    void DisplayRows(const QString& caption);
    void DrawHistogram();
    void ChooseYears(int first, int last);
    void BuildTree();
    void ShowPath(int value);
};

// Общие элементы оформления трёх вкладок.
QLabel* Heading(const QString& text);
QPushButton* Button(const QString& text, const QString& style = "");
QString WriteFile(QWidget* parent, const QString& name, const QString& filter, const std::string& data);

#include "Window.hpp"
#include <QtConcurrent/QtConcurrentRun>

QWidget* Window::ComparisonPage() {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->addWidget(Heading("Время построения индексов"));
    layout->addWidget(new QLabel("Для каждого порядка выполняется три замера на отдельном наборе данных."));
    auto* controls = new QHBoxLayout;
    auto* size = new QSpinBox;
    auto* seed = new QSpinBox;
    auto* field = new QComboBox;
    auto* run = Button("Сравнить", "primary");
    auto* save = Button("Сохранить CSV");
    save->setEnabled(false);
    size->setRange(1, 100000);
    size->setValue(10000);
    seed->setRange(0, INT_MAX);
    seed->setValue(42);
    field->addItems({"Год", "Год + фамилия"});
    controls->addWidget(new QLabel("Студентов"));
    controls->addWidget(size);
    controls->addWidget(new QLabel("Начальное число"));
    controls->addWidget(seed);
    controls->addWidget(field);
    controls->addStretch();
    controls->addWidget(run);
    controls->addWidget(save);
    layout->addLayout(controls);

    auto* status = new QLabel("Нажмите «Сравнить», чтобы получить среднее время в миллисекундах.");
    status->setObjectName("summary");
    layout->addWidget(status);
    auto* chartArea = new QWidget;
    auto* chart = new QGridLayout(chartArea);
    chart->setContentsMargins(0, 10, 0, 10);
    QStringList orders{"По возрастанию", "По убыванию", "Случайный порядок"};
    QList<QProgressBar*> bars;
    QList<QLabel*> values;
    for (int i = 0; i < 6; ++i) {
        chart->setRowStretch(i, 1);
        if (i % 2 == 0) chart->addWidget(Heading(orders[i / 2]), i, 0, 2, 1);
        chart->addWidget(new QLabel(i % 2 ? "Массив" : "АВЛ-дерево"), i, 1);
        auto* bar = new QProgressBar;
        bar->setObjectName(i % 2 ? "array" : "avl");
        bar->setRange(0, 1000);
        bar->setValue(0);
        bar->setTextVisible(false);
        bars << bar;
        values << new QLabel("—");
        chart->addWidget(bar, i, 2);
        chart->addWidget(values.last(), i, 3);
    }
    chart->setColumnStretch(2, 1);
    chart->setColumnMinimumWidth(3, 100);
    chart->setHorizontalSpacing(20);
    layout->addWidget(chartArea, 1);
    layout->addWidget(new QLabel("Чем короче полоса, тем быстрее построен индекс."));

    auto* job = new QFutureWatcher<Experiment>(page);
    connect(run, &QPushButton::clicked, page, [=] {
        run->setEnabled(false);
        save->setEnabled(false);
        status->setText("Выполняются 18 замеров…");
        for (int i = 0; i < 6; ++i) {
            bars[i]->setValue(0);
            values[i]->setText("—");
        }
        auto selected = field->currentIndex() ? IndexField::YearAndSurname : IndexField::Year;
        job->setFuture(QtConcurrent::run(Measure, size->value(), unsigned(seed->value()), selected));
    });
    connect(job, &QFutureWatcher<Experiment>::finished, page, [=] {
        run->setEnabled(true);
        try {
            auto data = job->result();
            auto& ms = data.averages;
            double peak = *std::max_element(ms.begin(), ms.end());
            for (int i = 0; i < 6; ++i) {
                bars[i]->setValue(peak > 0 ? qRound(1000 * ms[i] / peak) : 0);
                values[i]->setText(QLocale().toString(ms[i], 'f', ms[i] < 0.01 ? 5 : 3) + " мс");
            }
            status->setText(QString("Записей  %1    •    %2    •    Начальное число  %3")
                                .arg(data.count)
                                .arg(data.field == IndexField::Year ? "Год" : "Год + фамилия")
                                .arg(data.seed));
            save->setEnabled(true);
        } catch (const std::exception&) {
            status->setText("Не удалось выполнить замеры. Попробуйте уменьшить набор.");
        }
    });
    connect(save, &QPushButton::clicked, page,
            [=] { WriteFile(page, "benchmark.csv", "CSV (*.csv)", job->result().csv); });
    return page;
}

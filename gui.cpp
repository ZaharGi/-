#include "AppException.h"
#include "Auth.h"
#include "RiskFile.h"
#include "Utils.h"

#include <cstdint>
#include <limits>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVariant>
#include <QVBoxLayout>

using namespace std;

struct ThreatExample {
    const char* name;
    int probability;
    int damage;
};

constexpr ThreatExample threatExamples[] = {  // Примерные оценки для учебного реестра.
    {"Фишинг", 4, 4},
    {"Вредоносное ПО", 4, 4},
    {"Утечка данных", 2, 5},
    {"Компрометация учётной записи", 3, 4},
    {"Ошибка сотрудника", 4, 3},
    {"Случайное удаление данных", 3, 4},
    {"Отказ диска", 3, 4},
    {"Сбой электропитания", 3, 3},
    {"Сбой после обновления", 3, 3},
    {"Кража устройства", 2, 4},
};

struct MeasureExample {
    const char* text;
    bool reducesDamage;
};

constexpr MeasureExample measureExamples[] = {  // Учебная подсказка: известная мера снижает одну из оценок на один балл.
    {"Включить многофакторную аутентификацию", false},
    {"Обновить программное обеспечение", false},
    {"Настроить резервное копирование", true},
    {"Проверить восстановление из резервной копии", true},
    {"Ограничить права доступа", true},
    {"Провести обучение сотрудников", false},
    {"Установить источник бесперебойного питания", false},
    {"Включить шифрование данных", true},
};

static void allowCustomText(QComboBox& field, const string& value) {
    field.setEditable(true);
    field.setInsertPolicy(QComboBox::NoInsert);
    field.setEditText(QString::fromStdString(value));
}

static void setButtonLabels(QDialogButtonBox& buttons, const QString& action) {
    auto* accept = buttons.button(QDialogButtonBox::Ok);
    accept->setText(action);
    accept->setIcon(QIcon());
    if (auto* cancel = buttons.button(QDialogButtonBox::Cancel)) {
        cancel->setText("Отмена");
        cancel->setIcon(QIcon());
    }
}

struct FormButtons : QDialogButtonBox {
    FormButtons(QDialog& dialog, const QString& action)
        : QDialogButtonBox(Ok | Cancel, &dialog) {
        setButtonLabels(*this, action);
        connect(this, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    }
};

static bool showMessage(QWidget* parent, const QString& title, const QString& text, bool confirm = false) {
    QMessageBox message(parent);
    message.setWindowTitle(title);
    message.setTextFormat(Qt::PlainText);
    message.setText(text);
    message.setStandardButtons(confirm ? QMessageBox::Ok | QMessageBox::Cancel
                                       : QMessageBox::StandardButtons(QMessageBox::Ok));
    auto* accept = message.button(QMessageBox::Ok);
    accept->setText(confirm ? "Удалить" : "Закрыть");
    accept->setIcon(QIcon());
    if (confirm) {
        auto* cancel = message.button(QMessageBox::Cancel);
        cancel->setText("Отмена");
        cancel->setIcon(QIcon());
        message.setDefaultButton(QMessageBox::Cancel);
    }
    return message.exec() == QMessageBox::Ok;
}

static void showError(QWidget* parent, const exception& error) {
    showMessage(parent, "Ошибка", QString::fromUtf8(error.what()));
}

static bool signIn(Auth& auth, bool firstRun) {
    QDialog dialog;
    dialog.setWindowTitle(firstRun ? "Создание пользователя" : "Вход в реестр");
    dialog.setMinimumWidth(390);
    QFormLayout form(&dialog);
    QLineEdit login, password, confirmation;
    password.setEchoMode(QLineEdit::Password);
    confirmation.setEchoMode(QLineEdit::Password);
    form.addRow("Логин", &login);
    form.addRow("Пароль", &password);
    if (firstRun) {
        form.addRow("Повторите пароль", &confirmation);
    }
    FormButtons buttons(dialog, firstRun ? "Создать" : "Войти");
    form.addRow(&buttons);

    int attempts = 3;
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        try {
            const auto name = trim(login.text().toStdString());
            const auto secret = trim(password.text().toStdString());
            if (name.empty() || secret.empty() || utf8Length(name) > 20 || utf8Length(secret) > 20) {
                throw AppException("Логин и пароль должны содержать от 1 до 20 символов.");
            }
            if (firstRun) {
                if (secret != trim(confirmation.text().toStdString())) {
                    throw AppException("Пароли не совпадают.");
                }
                auth.addUser(name, secret);
                dialog.accept();
                return;
            }
            if (auth.check(name, secret)) {
                dialog.accept();
                return;
            }
            showMessage(&dialog, "Вход", QString("Неверный логин или пароль. Осталось попыток: %1.").arg(--attempts));
            if (attempts == 0) {
                dialog.reject();
            }
            password.clear();
            password.setFocus();
        } catch (const exception& error) {
            showError(&dialog, error);
        }
    });
    return dialog.exec() == QDialog::Accepted;
}

static bool editRisk(QWidget* parent, Risk& risk, IncidentLoss& loss, bool isNew) {
    QDialog dialog(parent);
    dialog.setWindowTitle(isNew ? "Добавление риска" : "Изменение риска");
    dialog.setMinimumWidth(460);
    QFormLayout form(&dialog);
    QLineEdit asset(QString::fromStdString(risk.getAsset()));
    QComboBox threat;
    for (const ThreatExample& example : threatExamples) {
        threat.addItem(QString::fromUtf8(example.name));
    }
    allowCustomText(threat, risk.getThreat());
    QComboBox vulnerability;
    vulnerability.addItems({
        "Слабый пароль",
        "Нет многофакторной аутентификации",
        "Устаревшее ПО",
        "Нет резервных копий",
        "Избыточные права доступа",
        "Сотрудники не обучены",
        "Нет резервного питания",
        "Нет шифрования данных",
    });
    allowCustomText(vulnerability, risk.getVulnerability());
    QSpinBox probability, damage;
    probability.setRange(1, 5);
    damage.setRange(1, 5);
    probability.setValue(risk.getProbability());
    damage.setValue(risk.getDamage());
    form.addRow("Актив", &asset);
    form.addRow("Угроза", &threat);
    QLabel suggestion;
    QPushButton applySuggestion("Подставить");
    applySuggestion.setAutoDefault(false);
    QHBoxLayout suggestionRow;
    suggestionRow.addWidget(&suggestion, 1);
    suggestionRow.addWidget(&applySuggestion);
    form.addRow(&suggestionRow);
    form.addRow("Уязвимость", &vulnerability);
    form.addRow("Вероятность", &probability);
    form.addRow("Ущерб", &damage);
    const QLocale rubles(QLocale::Russian);
    QSpinBox assetValue, lossPercent, downtimeRate, downtimeHours;
    for (QSpinBox* field : {&assetValue, &downtimeRate, &downtimeHours}) {
        field->setRange(0, numeric_limits<int>::max());
        field->setLocale(rubles);
        field->setGroupSeparatorShown(true);
    }
    assetValue.setValue(loss.assetRubles);
    lossPercent.setRange(0, 100);
    lossPercent.setValue(loss.lossPercent);
    downtimeRate.setValue(loss.downtimeHourlyRubles);
    downtimeHours.setValue(loss.downtimeHours);
    form.addRow("Стоимость актива, ₽", &assetValue);
    form.addRow("Доля потерь, %", &lossPercent);
    form.addRow("Ставка простоя, ₽/ч", &downtimeRate);
    form.addRow("Длительность простоя, ч", &downtimeHours);

    QLabel totalLoss;
    form.addRow("Потери при инциденте, ₽", &totalLoss);
    const auto readLoss = [&] {
        return IncidentLoss{assetValue.value(), lossPercent.value(), downtimeRate.value(), downtimeHours.value()};
    };
    const auto refreshLoss = [&] {
        totalLoss.setText(rubles.toString(readLoss().total()));
    };
    for (QSpinBox* field : {&assetValue, &lossPercent, &downtimeRate, &downtimeHours}) {
        QObject::connect(field, &QSpinBox::valueChanged, &dialog, refreshLoss);
    }
    refreshLoss();
    QLabel level;
    form.addRow("Величина риска", &level);

    const ThreatExample* suggested = nullptr;
    const auto refreshSuggestion = [&] {
        suggested = nullptr;
        const QString name = threat.currentText().trimmed();
        for (const ThreatExample& example : threatExamples) {
            if (name.compare(QString::fromUtf8(example.name), Qt::CaseInsensitive) == 0) {
                suggested = &example;
                break;
            }
        }
        if (suggested) {
            suggestion.setText(QString("Пример: вероятность %1, ущерб %2")
                                   .arg(suggested->probability).arg(suggested->damage));
        }
        suggestion.setVisible(suggested != nullptr);
        applySuggestion.setVisible(suggested != nullptr);
    };
    QObject::connect(&threat, &QComboBox::editTextChanged, &dialog, refreshSuggestion);
    QObject::connect(&applySuggestion, &QPushButton::clicked, &dialog, [&] {
        if (suggested) {
            probability.setValue(suggested->probability);
            damage.setValue(suggested->damage);
        }
    });
    refreshSuggestion();

    const auto refreshLevel = [&] {
        Risk preview;
        preview.setScores(probability.value(), damage.value());
        level.setText(QString("%1 (%2)").arg(preview.getLevel()).arg(
            QString::fromStdString(categoryWord(preview.getCategory()))));
    };
    QObject::connect(&probability, &QSpinBox::valueChanged, &dialog, refreshLevel);
    QObject::connect(&damage, &QSpinBox::valueChanged, &dialog, refreshLevel);
    refreshLevel();

    FormButtons buttons(dialog, "Сохранить");
    form.addRow(&buttons);
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        try {
            risk = Risk(risk.getId(), trim(asset.text().toStdString()), trim(threat.currentText().toStdString()),
                        trim(vulnerability.currentText().toStdString()), probability.value(), damage.value());
            loss = readLoss();
            dialog.accept();
        } catch (const AppException& error) {
            showError(&dialog, error);
        }
    });
    return dialog.exec() == QDialog::Accepted;
}

class RegistryWindow : public QWidget {
public:
    RegistryWindow() : file("risks.dat") {
        setWindowTitle("Риски");
        resize(1050, 620);
        auto* layout = new QVBoxLayout(this);
        auto* actions = new QHBoxLayout;
        auto* add = new QPushButton("Добавить");
        auto* edit = new QPushButton("Изменить");
        auto* remove = new QPushButton("Удалить");
        auto* measure = new QPushButton("Мера");
        auto* reload = new QPushButton("Обновить");
        actions->addWidget(add);
        actions->addWidget(edit);
        actions->addWidget(remove);
        actions->addWidget(measure);
        actions->addWidget(reload);
        actions->addStretch();
        layout->addLayout(actions);
        layout->addWidget(&table);
        layout->addWidget(&status);

        table.setColumnCount(10);
        table.setHorizontalHeaderLabels({"№", "Актив", "Угроза", "Уязвимость",
                                         "Вероятность", "Ущерб", "Балл", "Потери, ₽", "Категория", "Мера"});
        table.setSelectionBehavior(QAbstractItemView::SelectRows);
        table.setSelectionMode(QAbstractItemView::SingleSelection);
        table.setEditTriggers(QAbstractItemView::NoEditTriggers);
        table.setAlternatingRowColors(true);
        table.verticalHeader()->hide();
        auto* header = table.horizontalHeader();
        header->setSectionResizeMode(QHeaderView::ResizeToContents);
        for (int column : {1, 2, 3}) {
            header->setSectionResizeMode(column, QHeaderView::Stretch);
        }

        const auto updateActions = [this, edit, remove, measure] {
            const bool selected = table.currentRow() >= 0;
            edit->setEnabled(selected);
            remove->setEnabled(selected);
            measure->setEnabled(selected);
        };
        connect(&table, &QTableWidget::currentCellChanged, this, updateActions);
        connect(&table, &QTableWidget::cellDoubleClicked, this, [this] { editSelected(); });
        connect(edit, &QPushButton::clicked, this, [this] { editSelected(); });
        connect(remove, &QPushButton::clicked, this, [this] { removeSelected(); });
        connect(reload, &QPushButton::clicked, this, [this] { refresh(); });
        connect(add, &QPushButton::clicked, this, &RegistryWindow::addRisk);
        connect(measure, &QPushButton::clicked, this, &RegistryWindow::editMeasure);
        updateActions();
        refresh();
    }

private:
    RiskFile file;
    QTableWidget table;
    QLabel status;

    int selectedId() const {
        const auto* item = table.item(table.currentRow(), 0);
        return item ? item->data(Qt::DisplayRole).toInt() : 0;
    }

    void refresh(int selectId = 0) {
        table.setRowCount(0);
        status.setText("Реестр пуст. Нажмите «Добавить», чтобы создать первую запись.");
        try {
            if (!QFileInfo::exists(QString::fromStdString(file.getName()))) {
                return;
            }
            const auto risks = file.readAll();
            if (risks.empty()) {
                return;
            }
            const auto details = file.readDetails();
            const QLocale rubles(QLocale::Russian);
            table.setRowCount(static_cast<int>(risks.size()));
            int row = 0;
            for (const Risk& risk : risks) {
                setCell(row, 0, risk.getId());
                setCell(row, 1, QString::fromStdString(risk.getAsset()));
                setCell(row, 2, QString::fromStdString(risk.getThreat()));
                setCell(row, 3, QString::fromStdString(risk.getVulnerability()));
                setCell(row, 4, risk.getProbability());
                setCell(row, 5, risk.getDamage());
                setCell(row, 6, risk.getLevel());
                const auto entry = details.find(risk.getId());
                const RiskDetails data = entry == details.end() ? RiskDetails{} : entry->second;
                const int64_t totalLoss = data.loss.total();
                setCell(row, 7, totalLoss == 0 ? QString("—") : rubles.toString(totalLoss));
                setCell(row, 8, QString::fromStdString(categoryName(risk.getCategory())));
                setCell(row, 9, QString::fromStdString(measureStatus(data.measure)));
                table.item(row, 9)->setToolTip(QString::fromStdString(data.measure.text));
                if (risk.getId() == selectId) {
                    table.setCurrentCell(row, 0);
                }
                ++row;
            }
            status.setText(QString("Записей: %1").arg(table.rowCount()));
        } catch (const AppException& error) {
            status.setText("Не удалось загрузить реестр.");
            showError(this, error);
        }
    }

    void setCell(int row, int column, const QVariant& value) {
        auto* item = new QTableWidgetItem;
        item->setData(Qt::DisplayRole, value);
        item->setData(Qt::ToolTipRole, value.toString());
        if (value.typeId() == QMetaType::Int) {
            item->setTextAlignment(Qt::AlignCenter);
        }
        table.setItem(row, column, item);
    }

    void addRisk() {
        Risk risk;
        IncidentLoss loss;
        if (!editRisk(this, risk, loss, true)) {
            return;
        }
        try {
            const int id = file.add(risk, loss);
            refresh(id);
        } catch (const AppException& error) {
            showError(this, error);
        }
    }

    void editSelected() {
        const int id = selectedId();
        if (id == 0) {
            return;
        }
        try {
            Risk risk;
            if (!file.read(id, risk)) {
                throw AppException("Выбранная запись больше не существует.");
            }
            IncidentLoss loss = file.readDetails(id).loss;
            if (editRisk(this, risk, loss, false)) {
                if (!file.update(risk, loss)) {
                    throw AppException("Выбранная запись больше не существует.");
                }
                refresh(id);
            }
        } catch (const AppException& error) {
            showError(this, error);
        }
    }

    void editMeasure() {
        const int id = selectedId();
        if (id == 0) {
            return;
        }
        try {
            Risk risk;
            if (!file.read(id, risk)) {
                throw AppException("Выбранная запись больше не существует.");
            }
            const RiskMeasure measure = file.readMeasure(id);
            QDialog dialog(this);
            dialog.setWindowTitle(QString("Мера для риска №%1").arg(id));
            dialog.setMinimumWidth(420);
            QFormLayout form(&dialog);
            QComboBox text;
            for (const MeasureExample& example : measureExamples) {
                text.addItem(QString::fromUtf8(example.text));
            }
            allowCustomText(text, measure.text);
            QComboBox status;
            status.addItems({"Запланирована", "Выполнена"});
            status.setCurrentIndex(measure.done ? 1 : 0);
            form.addRow("Текст меры", &text);
            form.addRow("Статус", &status);

            QWidget scores;
            QFormLayout scoreForm(&scores);
            scoreForm.setContentsMargins(0, 0, 0, 0);
            QSpinBox probability, damage;
            probability.setRange(1, 5);
            damage.setRange(1, 5);
            probability.setValue(risk.getProbability());
            damage.setValue(risk.getDamage());

            QLabel suggestion;
            QPushButton applySuggestion("Подставить");
            applySuggestion.setAutoDefault(false);
            QHBoxLayout suggestionRow;
            suggestionRow.addWidget(&suggestion, 1);
            suggestionRow.addWidget(&applySuggestion);
            scoreForm.addRow(&suggestionRow);
            scoreForm.addRow("Новая вероятность", &probability);
            scoreForm.addRow("Новый ущерб", &damage);
            form.addRow(&scores);
            scores.hide();

            int suggestedProbability = risk.getProbability();
            int suggestedDamage = risk.getDamage();
            const auto refreshSuggestion = [&] {
                const QString name = text.currentText().trimmed();
                for (const MeasureExample& example : measureExamples) {
                    if (name.compare(QString::fromUtf8(example.text), Qt::CaseInsensitive) != 0) {
                        continue;
                    }
                    suggestedProbability = risk.getProbability();
                    suggestedDamage = risk.getDamage();
                    if (example.reducesDamage) {
                        suggestedDamage = qMax(1, suggestedDamage - 1);
                    } else {
                        suggestedProbability = qMax(1, suggestedProbability - 1);
                    }
                    suggestion.setText(QString("Пример: вероятность %1, ущерб %2")
                                           .arg(suggestedProbability).arg(suggestedDamage));
                    suggestion.show();
                    applySuggestion.show();
                    return;
                }
                suggestion.hide();
                applySuggestion.hide();
            };
            connect(&text, &QComboBox::editTextChanged, &dialog, refreshSuggestion);
            connect(&applySuggestion, &QPushButton::clicked, &dialog, [&] {
                probability.setValue(suggestedProbability);
                damage.setValue(suggestedDamage);
            });
            refreshSuggestion();
            connect(&status, &QComboBox::currentIndexChanged, &dialog, [&](int index) {
                scores.setVisible(index == 1 && !measure.done);
            });

            FormButtons buttons(dialog, "Сохранить");
            form.addRow(&buttons);

            connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
                try {
                    const RiskMeasure edited{text.currentText().toStdString(), status.currentIndex() == 1};
                    if (edited.done && !measure.done) {
                        file.completeMeasure(id, edited, probability.value(), damage.value());
                    } else {
                        file.saveMeasure(id, edited);
                    }
                    dialog.accept();
                } catch (const AppException& error) {
                    showError(&dialog, error);
                }
            });
            if (dialog.exec() == QDialog::Accepted) {
                refresh(id);
            }
        } catch (const AppException& error) {
            showError(this, error);
        }
    }

    void removeSelected() {
        const int id = selectedId();
        if (id == 0) {
            return;
        }
        if (!showMessage(this, "Удаление записи", QString("Удалить запись №%1?").arg(id), true)) {
            return;
        }
        try {
            if (!file.remove(id)) {
                throw AppException("Выбранная запись больше не существует.");
            }
            refresh();
        } catch (const AppException& error) {
            showError(this, error);
        }
    }
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyleSheet("QLineEdit, QSpinBox { border: 1px solid palette(mid); border-radius: 0; padding: 3px; }");
    Auth auth;
    if (!auth.hasUsers() && !signIn(auth, true)) {
        return 0;
    }
    if (!signIn(auth, false)) {
        return 0;
    }
    RegistryWindow window;
    window.show();
    return app.exec();
}

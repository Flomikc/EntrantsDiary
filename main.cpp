#include <QApplication>
#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QMessageBox>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QScrollArea>
#include <QFrame>
#include <QTimer> // ← ДОБАВЬТЕ
#include <QDebug> // ← ДОБАВЬТЕ
#include "tutorialoverlay.h"
#include "authdialog.h"
#include "databasemanager.h"
#include "documentwidget.h"
#include <QFileDialog>
#include <QStandardPaths>
#include <QFile>
#include <QBuffer>
#include <QPainter>
#include <QPainterPath>
#include <QBitmap>
#include "editformmanager.h"
#include <QSettings>
#include <QInputDialog>

void showStyledMessageBox(QWidget* parent, const QString& title, const QString& message, QMessageBox::Icon icon = QMessageBox::Information)
{
    QMessageBox msgBox(parent);
    msgBox.setWindowTitle(title);
    msgBox.setText(message);
    msgBox.setIcon(icon);

    // Принудительно применяем стиль ко всем элементам
    msgBox.setStyleSheet(
        "QMessageBox {"
        "    background-color: white;"
        "    color: #602F48;"
        "    border: 2px solid #602F48;"
        "    border-radius: 10px;"
        "}"
        "QMessageBox QLabel {"
        "    color: #602F48 !important;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "    background-color: white;"
        "}"
        "QMessageBox QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    padding: 8px 16px;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "    min-width: 80px;"
        "}"
        "QMessageBox QPushButton:hover {"
        "    background-color: #502040;"
        "}"
        );

    // Принудительно обновляем стиль
    msgBox.setPalette(QPalette(QColor(255, 255, 255)));

    msgBox.exec();
}


void updateAvatarInProfile(QLabel* avatarLabel, int userId)
{
    QByteArray avatarData = DatabaseManager::instance().getUserAvatar(userId);
    QPixmap avatarPixmap;

    qDebug() << "Loading avatar for user" << userId << "Data size:" << avatarData.size();

    if (!avatarData.isEmpty() && avatarData.size() > 100) {
        bool loaded = avatarPixmap.loadFromData(avatarData);
        qDebug() << "Avatar loaded from DB:" << loaded << "Size:" << avatarPixmap.size();

        if (!loaded) {
            avatarPixmap = QPixmap(":/images/default_avatar.png");
        }
    } else {
        avatarPixmap = QPixmap(":/images/default_avatar.png");
    }

    // Если стандартная аватарка тоже не загрузилась
    if (avatarPixmap.isNull()) {
        avatarPixmap = QPixmap(180, 180);
        avatarPixmap.fill(QColor("#602F48"));
    }

    // Создаем круглое изображение
    QPixmap roundedPixmap(168, 168);
    roundedPixmap.fill(Qt::transparent);

    QPainter painter(&roundedPixmap);
    painter.setRenderHint(QPainter::Antialiasing);

    // Создаем круглую область отсечения
    QPainterPath path;
    path.addEllipse(0, 0, 168, 168);
    painter.setClipPath(path);

    // Рисуем изображение внутри круга
    painter.drawPixmap(0, 0, 168, 168, avatarPixmap);
    painter.end();

    avatarLabel->setPixmap(roundedPixmap);
    avatarLabel->setScaledContents(false);
    qDebug() << "Rounded avatar set to label";
}

// Функция для обновления статистики (добавить в начало main.cpp)
void updateUserStatistics(int userId, QLabel* totalValue, QLabel* budgetValue, QLabel* paidValue)
{
    if (!totalValue || !budgetValue || !paidValue) return;

    QVariantMap stats = DatabaseManager::instance().getUserStatistics(userId);
    totalValue->setText(stats["totalPosts"].toString());
    budgetValue->setText(stats["totalBudgetSeats"].toString());
    paidValue->setText(stats["totalPaidSeats"].toString());
}

// Функция для создания UI элемента документа из данных БД
void createDocumentRecord(const QVariantMap& documentData, QVBoxLayout* layout)
{
    QWidget *documentWidget = new QWidget();
    documentWidget->setStyleSheet(
        "QWidget {"
        "    background-color: white;"
        "    border-radius: 10px;"
        "    border: 2px solid #602F48;"
        "}"
        );
    documentWidget->setFixedWidth(218);
    documentWidget->setMinimumHeight(150);

    QVBoxLayout *docLayout = new QVBoxLayout(documentWidget);
    docLayout->setContentsMargins(15, 10, 15, 15);
    docLayout->setSpacing(10);

    // Верхняя строка с названием и кнопкой скачивания
    QHBoxLayout *headerLayout = new QHBoxLayout();
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(4);

    // Название документа ИЗ БД
    QLabel *nameLabel = new QLabel(documentData["nameofdocument"].toString());
    nameLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #602F48;");
    nameLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    // Кнопка скачивания
    QPushButton *downloadButton = new QPushButton("Скачать");
    downloadButton->setFixedSize(80, 25);
    downloadButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 12px;"
        "    font-weight: light;"
        "}"
        "QPushButton:hover {"
        "    background-color: #602F48;"
        "    font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #602F48;"
        "    font-weight: bold;"
        "}"
        );

    headerLayout->addWidget(nameLabel);
    headerLayout->addWidget(downloadButton);

    docLayout->addLayout(headerLayout);

    // Линия-разделитель
    QFrame *line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    line->setStyleSheet("background-color: #602F48;");
    line->setFixedHeight(2);
    docLayout->addWidget(line);

    // Контейнер для списка фотографий
    QVBoxLayout *photosLayout = new QVBoxLayout();
    photosLayout->setContentsMargins(0, 5, 0, 5);
    photosLayout->setSpacing(8);

    // Получаем ID документа для загрузки фотографий
    int documentId = documentData["documentlibrary_id"].toInt();

    // Проверяем какие фотографии есть в БД (здесь нужен метод из DatabaseManager)
    // Пока используем заглушку - предполагаем что есть 1 фото
    QStringList photoNames;
    photoNames << "Основная страница"; // Заглушка

    // TODO: Реализовать загрузку реальных названий фото из БД
    // через DatabaseManager::getDocumentPhotoNames(documentId)

    // Отображаем существующие фотографии
    for (const QString &photoName : photoNames) {
        QHBoxLayout *photoRowLayout = new QHBoxLayout();
        photoRowLayout->setContentsMargins(0, 0, 0, 0);
        photoRowLayout->setSpacing(0);

        QLabel *photoLabel = new QLabel(photoName);
        photoLabel->setStyleSheet("font-size: 14px; color: #602F48;");
        photoLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        QPushButton *deleteButton = new QPushButton();
        deleteButton->setFixedSize(28, 24);
        deleteButton->setStyleSheet(
            "QPushButton {"
            "    background-image: url(':/images/TR.png');"
            "    background-repeat: no-repeat;"
            "    background-position: center;"
            "    background-color: transparent;"
            "    border: none;"
            "}"
            "QPushButton:hover {"
            "    background-color: rgba(96, 47, 72, 0.1);"
            "    border-radius: 3px;"
            "}"
            );

        photoRowLayout->addWidget(photoLabel, 1);
        photoRowLayout->addWidget(deleteButton);

        photosLayout->addLayout(photoRowLayout);
    }

    docLayout->addLayout(photosLayout);

    // Кнопка "Добавить фотографию" (всегда показываем, если меньше 4 фото)
    if (photoNames.size() < 4) {
        QPushButton *addPhotoButton = new QPushButton("Добавить фотографию");
        addPhotoButton->setFixedHeight(35);
        addPhotoButton->setStyleSheet(
            "QPushButton {"
            "    background-color: transparent;"
            "    color: #602F48;"
            "    border: 2px dashed #602F48;"
            "    border-radius: 8px;"
            "    font-size: 13px;"
            "    font-weight: light;"
            "}"
            "QPushButton:hover {"
            "    background-color: rgba(96, 47, 72, 0.1);"
            "    font-weight: bold;"
            "}"
            "QPushButton:pressed {"
            "    background-color: rgba(96, 47, 72, 0.2);"
            "    font-weight: bold;"
            "}"
            );

        docLayout->addWidget(addPhotoButton);
    }

    layout->addWidget(documentWidget);
}

// Функция для создания UI элемента записи о вузе из данных БД
void createPostRecord(const QVariantMap& postData, QVBoxLayout* layout, int userId, QWidget* parentWindow,
                     QLineEdit* nameInput_ptr, QLineEdit* specialtyInput_ptr,
                     QLineEdit* addressInput_ptr, QLineEdit* phoneInput_ptr,
                     QLineEdit* budgetInput_ptr, QLineEdit* paidInput_ptr,
                     QLineEdit* originalsInput_ptr, QLineEdit* copiesInput_ptr,
                     QComboBox* educationFormComboBox_ptr, QComboBox* additionalComboBox_ptr,
                     QCheckBox* originalsCheckbox_ptr, QPushButton* addFormButton_ptr,
                     bool* isEditingMode, int* currentEditingPostId,
                     EditFormManager* editManager, QLabel* background,
                     QStackedWidget* contentStack,
                     std::function<void(int)> updateButtonStyles,
                     QLabel* overlay, QWidget* rightPanel,
                     QWidget* addPageForm, QWidget* navigationPanel)
{
    QFrame *recordFrame = new QFrame();
    recordFrame->setProperty("state", "default");
    recordFrame->setFixedSize(822, 112);

    // Сохраняем ID записи в свойство frame
    recordFrame->setProperty("post_id", postData["posts_id"].toInt());

    // Устанавливаем стиль
    recordFrame->setStyleSheet(
        "QFrame {"
        "    background-image: url(:/images/basedata.png);"
        "    background-repeat: no-repeat;"
        "    background-position: left top;"
        "    background-origin: content;"
        "    border: none;"
        "    border-radius: 8px;"
        "    padding: 12px;"
        "}"
        "QFrame[state=\"default\"] {"
        "    background-image: url(:/images/basedata.png);"
        "}"
        "QFrame[state=\"expanded\"] {"
        "    background-image: url(:/images/bigbasedata.png);"
        "}"
        "QFrame[state=\"actions\"] {"
        "    background-image: url(:/images/basedatasettings.png);"
        "}"
        );

    // Основной layout
    QVBoxLayout *mainRecordLayout = new QVBoxLayout(recordFrame);
    mainRecordLayout->setContentsMargins(20, 15, 20, 15);
    mainRecordLayout->setSpacing(0);

    // === ВЕРХНЯЯ ЧАСТЬ ===
    QWidget *topWidget = new QWidget();
    topWidget->setFixedHeight(60);
    topWidget->setStyleSheet("background: transparent;");

    QHBoxLayout *topLayout = new QHBoxLayout(topWidget);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(0);

    // Левая часть - информация ИЗ БД
    QVBoxLayout *leftInfoLayout = new QVBoxLayout();
    leftInfoLayout->setContentsMargins(0, 0, 0, 0);
    leftInfoLayout->setSpacing(4);

    // Название университета ИЗ БД
    QLabel *uniName = new QLabel(postData["nameoforganization"].toString());
    uniName->setStyleSheet(
        "QLabel {"
        "    font-size: 16px;"
        "    font-weight: bold;"
        "    color: white;"
        "    background: transparent;"
        "    padding: 0px;"
        "}"
        );
    leftInfoLayout->addWidget(uniName);

    // Специальность ИЗ БД
    QLabel *specialty = new QLabel("🎓 " + postData["Speciality"].toString());
    specialty->setStyleSheet(
        "QLabel {"
        "    font-size: 13px;"
        "    color: white;"
        "    background: transparent;"
        "    padding: 0px;"
        "}"
        );
    leftInfoLayout->addWidget(specialty);

    topLayout->addLayout(leftInfoLayout);
    topLayout->addStretch();

    // Правая часть - кнопки управления
    QHBoxLayout *buttonsLayout = new QHBoxLayout();
    buttonsLayout->setContentsMargins(0, 0, 0, 0);
    buttonsLayout->setSpacing(16);

    // Кнопка разворачивания/сворачивания (изначально видима)
    QPushButton *expandButton = new QPushButton();
    expandButton->setFixedSize(30, 30);
    expandButton->setStyleSheet(
        "QPushButton {"
        "    background-color: rgba(96, 47, 72, 0.7);"
        "    border: 1px solid #602F48;"
        "    border-radius: 4px;"
        "    color: white;"
        "    font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(96, 47, 72, 1);"
        "}"
        "QPushButton:pressed {"
        "    background-color: rgba(96, 47, 72, 1);"
        "}"
        );
    expandButton->setText("▼");
    expandButton->setVisible(true);

    // Кнопка дополнительных действий
    QPushButton *actionsButton = new QPushButton();
    actionsButton->setFixedSize(30, 30);
    actionsButton->setStyleSheet(
        "QPushButton {"
        "    background-color: rgba(96, 47, 72, 0.7);"
        "    border: 1px solid #602F48;"
        "    border-radius: 4px;"
        "    color: white;"
        "    font-size: 12px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(96, 47, 72, 1);"
        "}"
        "QPushButton:pressed {"
        "    background-color: rgba(96, 47, 72, 1);"
        "}"
        );
    actionsButton->setText("⋮");

    // Контейнер для кнопок действий (редактировать, дублировать, удалить)
    QWidget *actionButtonsWidget = new QWidget();
    actionButtonsWidget->setFixedSize(120, 56); // 24x26 * 3 кнопки
    QVBoxLayout *actionButtonsLayout = new QVBoxLayout(actionButtonsWidget);
    actionButtonsLayout->setContentsMargins(0, 0, 0, 0);
    actionButtonsLayout->setSpacing(0);
    actionButtonsWidget->setVisible(false);

    // Кнопка Редактировать
    QPushButton *editButton = new QPushButton();
    editButton->setFixedSize(120, 18);
    editButton->setStyleSheet(
        "QPushButton {"
        "    background-color: rgba(34, 139, 34, 0);"  // Зеленый
        "    border: 2px solid #602F48;"
        "    border-radius: 4px;"
        "    color: white;"
        "    font-size: 10px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(34, 139, 34, 0);"
        "}"
        );
    editButton->setText("Редактировать");

    // Кнопка Дублировать
    QPushButton *duplicateButton = new QPushButton();
    duplicateButton->setFixedSize(120, 18);
    duplicateButton->setStyleSheet(
        "QPushButton {"
        "    background-color: rgba(65, 105, 225, 0);"  // Синий
        "    border: 2px solid #602F48;"
        "    border-radius: 4px;"
        "    color: white;"
        "    font-size: 10px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(65, 105, 225, 0);"
        "}"
        );
    duplicateButton->setText("Дублировать");

    // Кнопка Удалить
    QPushButton *deleteButton = new QPushButton();
    deleteButton->setFixedSize(120, 18);
    deleteButton->setStyleSheet(
        "QPushButton {"
        "    background-color: rgba(178, 34, 34, 0);"  // Красный
        "    border: 2px solid #602F48;"
        "    border-radius: 4px;"
        "    color: white;"
        "    font-size: 10px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(178, 34, 34, 0);"
        "}"
        );
    deleteButton->setText("Удалить");

    // Добавляем кнопки действий в layout
    actionButtonsLayout->addWidget(editButton);
    actionButtonsLayout->addWidget(duplicateButton);
    actionButtonsLayout->addWidget(deleteButton);

    // Добавляем кнопки в основной layout
    buttonsLayout->addWidget(actionButtonsWidget);
    buttonsLayout->addWidget(expandButton);
    buttonsLayout->addWidget(actionsButton);
    topLayout->addLayout(buttonsLayout);

    mainRecordLayout->addWidget(topWidget);

    // === НИЖНЯЯ ЧАСТЬ (раскрывающаяся) ===
    QWidget *expandableWidget = new QWidget();
    expandableWidget->setVisible(false);
    expandableWidget->setStyleSheet("background: transparent;");
    QVBoxLayout *expandableLayout = new QVBoxLayout(expandableWidget);
    expandableLayout->setContentsMargins(0, 6, 0, 0);
    expandableLayout->setSpacing(8);

    // Первая строка - адрес и телефон ИЗ БД
    QHBoxLayout *infoRow1 = new QHBoxLayout();
    infoRow1->setContentsMargins(0, 0, 0, 0);

    QLabel *address = new QLabel("📍 " + postData["addressoforg"].toString());
    address->setStyleSheet(
        "QLabel {"
        "    font-size: 12px;"
        "    color: white;"
        "    background: transparent;"
        "    padding: 0px;"
        "}"
        );
    infoRow1->addWidget(address);
    infoRow1->addStretch();

    QLabel *phone = new QLabel("📞 " + postData["phone"].toString());
    phone->setStyleSheet(
        "QLabel {"
        "    font-size: 12px;"
        "    color: white;"
        "    background: transparent;"
        "    padding: 0px;"
        "}"
        );
    infoRow1->addWidget(phone);

    expandableLayout->addLayout(infoRow1);

    // Вторая строка - бюджетные и платные места ИЗ БД
    QHBoxLayout *numbersLayout = new QHBoxLayout();
    numbersLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *budgetLabel = new QLabel(QString("💰 Бюджет: %1").arg(postData["numberofseatsbudget"].toInt()));
    budgetLabel->setStyleSheet(
        "QLabel {"
        "    font-size: 11px;"
        "    color: white;"
        "    background: transparent;"
        "    padding: 2px 0px;"
        "}"
        );
    numbersLayout->addWidget(budgetLabel);

    QLabel *paidLabel = new QLabel(QString("💳 Платно: %1").arg(postData["numberofseatspaid"].toInt()));
    paidLabel->setStyleSheet(
        "QLabel {"
        "    font-size: 11px;"
        "    color: white;"
        "    background: transparent;"
        "    padding: 2px 0px;"
        "}"
        );
    numbersLayout->addWidget(paidLabel);

    numbersLayout->addStretch();
    expandableLayout->addLayout(numbersLayout);

    // Третья строка - места по оригиналам и копиям ИЗ БД
    QHBoxLayout *placesLayout = new QHBoxLayout();
    placesLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *originalsPlace = new QLabel(QString("📄 Оригиналы: %1").arg(postData["placetooriginal"].toString()));
    originalsPlace->setStyleSheet(
        "QLabel {"
        "    font-size: 11px;"
        "    color: white;"
        "    background: transparent;"
        "    padding: 2px 0px;"
        "}"
        );
    placesLayout->addWidget(originalsPlace);

    QLabel *copiesPlace = new QLabel(QString("📋 Копии: %1").arg(postData["placetocopy"].toString()));
    copiesPlace->setStyleSheet(
        "QLabel {"
        "    font-size: 11px;"
        "    color: white;"
        "    background: transparent;"
        "    padding: 2px 0px;"
        "}"
        );
    placesLayout->addWidget(copiesPlace);

    placesLayout->addStretch();
    expandableLayout->addLayout(placesLayout);

    // Четвертая строка - форма обучения и тип документов ИЗ БД
    QHBoxLayout *formLayout = new QHBoxLayout();
    formLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *educationForm = new QLabel("🎯 " + postData["nameofform"].toString());
    educationForm->setStyleSheet(
        "QLabel {"
        "    font-size: 11px;"
        "    color: white;"
        "    background: transparent;"
        "    padding: 2px 0px;"
        "}"
        );
    formLayout->addWidget(educationForm);

    QLabel *originalsStatus = new QLabel(postData["nameoftype"].toString() == "Оригиналы" ? "✅ Оригиналы" : "❌ Копии");
    originalsStatus->setStyleSheet(
        "QLabel {"
        "    font-size: 11px;"
        "    font-weight: bold;"
        "    color: white;"
        "    background: transparent;"
        "    padding: 2px 0px;"
        "}"
        );
    formLayout->addWidget(originalsStatus);

    formLayout->addStretch();
    expandableLayout->addLayout(formLayout);

    // Пятая строка - статус заявки ИЗ БД
    QHBoxLayout *statusLayout = new QHBoxLayout();
    statusLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *statusValue = new QLabel("📊 " + postData["nameofstatus"].toString());
    statusValue->setStyleSheet(
        "QLabel {"
        "    font-size: 12px;"
        "    font-weight: bold;"
        "    color: white;"
        "    background: transparent;"
        "    padding: 2px 0px;"
        "}"
        );

    statusLayout->addWidget(statusValue);
    statusLayout->addStretch();
    expandableLayout->addLayout(statusLayout);

    mainRecordLayout->addWidget(expandableWidget);

    // === ФУНКЦИЯ ДЛЯ ОБНОВЛЕНИЯ СТИЛЯ ===
    auto updateFrameStyle = [recordFrame, expandableWidget, expandButton, actionButtonsWidget](const QString& state) {
        recordFrame->setProperty("state", state);

        if (state == "default") {
            recordFrame->setFixedSize(822, 112);
            expandableWidget->setVisible(false);
            expandButton->setText("▼");
            expandButton->setVisible(true);
            actionButtonsWidget->setVisible(false);
        } else if (state == "expanded") {
            recordFrame->setFixedSize(822, 218);
            expandableWidget->setVisible(true);
            expandButton->setText("▲");
            expandButton->setVisible(true);
            actionButtonsWidget->setVisible(false);
        } else if (state == "actions") {
            recordFrame->setFixedSize(822, 112);
            expandableWidget->setVisible(false);
            expandButton->setVisible(false);
            actionButtonsWidget->setVisible(true);
        }

        // Принудительное обновление стиля
        recordFrame->style()->unpolish(recordFrame);
        recordFrame->style()->polish(recordFrame);
        recordFrame->update();
    };

    // === ОБРАБОТЧИКИ СОБЫТИЙ ===

    // Обработчик кнопки разворачивания
    QObject::connect(expandButton, &QPushButton::clicked, [recordFrame, updateFrameStyle]() {
        QString currentState = recordFrame->property("state").toString();
        if (currentState == "default") {
            updateFrameStyle("expanded");
        } else if (currentState == "expanded") {
            updateFrameStyle("default");
        } else if (currentState == "actions") {
            updateFrameStyle("expanded");
        }
    });

    // Обработчик кнопки действий (троеточие)
    QObject::connect(actionsButton, &QPushButton::clicked, [recordFrame, updateFrameStyle]() {
        QString currentState = recordFrame->property("state").toString();
        if (currentState == "actions") {
            updateFrameStyle("default");
        } else {
            updateFrameStyle("actions");
        }
    });

    // Обработчик кнопки редактирования - ИСПРАВЛЕННАЯ ВЕРСИЯ
    QObject::connect(editButton, &QPushButton::clicked, [postData, userId, recordFrame, parentWindow, layout, updateFrameStyle,
                       nameInput_ptr, specialtyInput_ptr, addressInput_ptr, phoneInput_ptr, budgetInput_ptr, paidInput_ptr,
                       originalsInput_ptr, copiesInput_ptr, educationFormComboBox_ptr, additionalComboBox_ptr, originalsCheckbox_ptr,
                       background, contentStack, updateButtonStyles, overlay, rightPanel, addPageForm, navigationPanel,
                       isEditingMode, currentEditingPostId, editManager, addFormButton_ptr]() {  // УБРАТЬ & перед isEditingMode и currentEditingPostId

        // Закрываем меню действий
        updateFrameStyle("default");

        qDebug() << "Редактирование записи:" << postData["posts_id"].toInt();

        // Устанавливаем режим редактирования
        *isEditingMode = true;  // ДОБАВИТЬ разыменование указателя
        *currentEditingPostId = postData["posts_id"].toInt();  // ДОБАВИТЬ разыменование указателя

        // Переходим на страницу добавления
        background->setPixmap(QPixmap(":/images/ADD.png").scaled(1200, 800));
        contentStack->setCurrentIndex(1);
        updateButtonStyles(1);

        // Показываем overlay и форму
        overlay->setGeometry(66, 0, 1200, 800);
        overlay->show();
        overlay->raise();
        addPageForm->show();
        addPageForm->raise();
        navigationPanel->raise();
        rightPanel->setEnabled(false);

        // Заполняем форму данными записи - ИСПРАВИТЬ на ->
        editManager->populateFormWithData(postData,  // ЗАМЕНИТЬ . на ->
                                        nameInput_ptr, specialtyInput_ptr, addressInput_ptr, phoneInput_ptr,
                                        budgetInput_ptr, paidInput_ptr, originalsInput_ptr, copiesInput_ptr,
                                        educationFormComboBox_ptr, additionalComboBox_ptr, originalsCheckbox_ptr);

        // Изменяем текст кнопки на "Сохранить изменения"
        addFormButton_ptr->setText("Сохранить изменения");
        addFormButton_ptr->setProperty("isEditing", true);
    });

    // Обработчик кнопки дублирования - ИСПРАВЛЕННАЯ ВЕРСИЯ
    QObject::connect(duplicateButton, &QPushButton::clicked, [postData, userId, recordFrame, parentWindow, layout, updateFrameStyle,
                       nameInput_ptr, specialtyInput_ptr, addressInput_ptr, phoneInput_ptr, budgetInput_ptr, paidInput_ptr,
                       originalsInput_ptr, copiesInput_ptr, educationFormComboBox_ptr, additionalComboBox_ptr, originalsCheckbox_ptr,
                       addFormButton_ptr, isEditingMode, currentEditingPostId, editManager, background, contentStack,
                       updateButtonStyles, overlay, rightPanel, addPageForm, navigationPanel]() {
        // Закрываем меню действий
        updateFrameStyle("default");

        // Используем стандартные значения для ID (так как их может не быть в postData)
        int newPostId = DatabaseManager::instance().createPost(
            userId,
            postData["nameoforganization"].toString() + " (копия)",
            postData["addressoforg"].toString(),
            1, // status_id по умолчанию
            1, // formofstudy_id по умолчанию
            1, // typeofdocuments_id по умолчанию
            postData["phone"].toString(),
            postData["placetooriginal"].toString(),
            postData["placetocopy"].toString(),
            postData["numberofseatspaid"].toInt(),
            postData["numberofseatsbudget"].toInt(),
            postData["Speciality"].toString()
            );

        if (newPostId != -1) {
            QMessageBox::information(parentWindow, "Успех", "Запись успешно дублирована!");

            // Загружаем новую запись из БД
            QVector<QVariantMap> userPosts = DatabaseManager::instance().getUserPosts(userId);
            QVariantMap newPostData;
            for (const auto& post : userPosts) {
                if (post["posts_id"].toInt() == newPostId) {
                    newPostData = post;
                    break;
                }
            }

            // Создаем новый элемент в интерфейсе
            if (!newPostData.isEmpty()) {
                createPostRecord(newPostData, layout, userId, parentWindow,
                               nameInput_ptr, specialtyInput_ptr, addressInput_ptr, phoneInput_ptr,
                               budgetInput_ptr, paidInput_ptr, originalsInput_ptr, copiesInput_ptr,
                               educationFormComboBox_ptr, additionalComboBox_ptr, originalsCheckbox_ptr,
                               addFormButton_ptr, isEditingMode, currentEditingPostId, editManager,  // ← УБРАТЬ &
                               background, contentStack, updateButtonStyles, overlay, rightPanel,
                               addPageForm, navigationPanel);
            }
        } else {
            QMessageBox::warning(parentWindow, "Ошибка", "Не удалось дублировать запись");
        }
    });

    // Обработчик кнопки удаления
    QObject::connect(deleteButton, &QPushButton::clicked, [postData, userId, recordFrame, parentWindow, layout, updateFrameStyle]() {
        // Закрываем меню действий
        updateFrameStyle("default");

        // Подтверждение удаления
        QMessageBox::StandardButton reply;
        reply = QMessageBox::question(parentWindow, "Подтверждение удаления",
                                      "Вы уверены, что хотите удалить запись:\n" +
                                          postData["nameoforganization"].toString() + "?",
                                      QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            // Удаляем запись из БД
            bool success = DatabaseManager::instance().deletePost(postData["posts_id"].toInt());

            if (success) {
                QMessageBox::information(parentWindow, "Успех", "Запись успешно удалена!");

                // Удаляем элемент из интерфейса
                recordFrame->setParent(nullptr);
                recordFrame->deleteLater();
            } else {
                QMessageBox::warning(parentWindow, "Ошибка", "Не удалось удалить запись");
            }
        }
    });

    layout->addWidget(recordFrame);
}


int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setStyleSheet(
        "QDialog {"
        "    background-color: white;"
        "    color: #602F48;"
        "}"
        "QMessageBox {"
        "    background-color: white;"
        "    color: #602F48;"
        "}"
        "QMessageBox QLabel {"
        "    color: #602F48;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "}"
        "QMessageBox QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    padding: 8px 16px;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "    min-width: 80px;"
        "}"
        "QInputDialog {"
        "    background-color: white;"
        "    color: #602F48;"
        "}"
        "QInputDialog QLabel {"
        "    color: #602F48;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "}"
        "QInputDialog QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 8px;"
        "    font-size: 14px;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QInputDialog QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    padding: 8px 16px;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "    min-width: 80px;"
        "}"
        );

    // Сначала показываем диалог аутентификации
    AuthDialog authDialog;

    if (authDialog.exec() != QDialog::Accepted) {
        return 0;
    }

    // Получаем данные пользователя
    QString username = authDialog.getUsername();
    bool rememberMe = authDialog.rememberMe();
    bool isNewUser = authDialog.isNewUser();

    // Получаем ID пользователя из БД
    int userId = DatabaseManager::instance().getUserId(username);
    if (userId == -1) {
        QMessageBox::critical(nullptr, "Ошибка", "Пользователь не найден в базе данных");
        return 0;
    }

    // Переменные для управления редактированием
    bool isEditingMode = false;
    int currentEditingPostId = -1;
    EditFormManager editManager;

    // Загружаем данные пользователя из БД
    QVariantMap userStats = DatabaseManager::instance().getUserStatistics(userId);
    QVector<QVariantMap> userPosts = DatabaseManager::instance().getUserPosts(userId);
    QVector<QVariantMap> userDocuments = DatabaseManager::instance().getUserDocuments(userId);
    // Теперь создаем и показываем главное окно приложения
    QMainWindow window;
    window.setFixedSize(1200, 800);

    // Центральный виджет для главного окна
    QWidget *centralWidget = new QWidget(&window);
    window.setCentralWidget(centralWidget);

    // Главный layout для разделения на левую и правую части
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // === СЛОЙ 1: Фоновое изображение на ВСЕ окно ===
    QLabel *background = new QLabel(centralWidget);
    background->setPixmap(QPixmap(":/images/Profile.png").scaled(1200, 800));
    background->setGeometry(0, 0, 1200, 800);
    background->lower(); // Отправляем фон на задний план






    // === СЛОЙ 2: Правая панель с записями ===
    QWidget *rightPanel = new QWidget();
    rightPanel->setFixedWidth(860);
    rightPanel->setStyleSheet("QWidget { background: transparent; }");

    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(10, 10, 10, 10);
    rightLayout->setSpacing(15);

    // Заголовок правой панели
    QLabel *recordsTitle = new QLabel("");
    recordsTitle->setStyleSheet(
        "QLabel {"
        "    font-size: 20px;"
        "    font-weight: bold;"
        "    color: #602F48;"
        "    padding: 10px;"
        "    background-color: transparent;"
        "    border-radius: 8px;"
        "}"
        );
    recordsTitle->setAlignment(Qt::AlignCenter);
    rightLayout->addWidget(recordsTitle);

    // Область прокрутки для записей
    QScrollArea *scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setStyleSheet(
        "QScrollArea {"
        "    border: none;"
        "    background-color: transparent;"
        "    padding-right: 8px;" // Добавляем отступ для скроллбара
        "}"
        "QScrollBar:vertical {"
        "    background-color: rgba(233, 236, 239, 150);"
        "    width: 8px;"
        "    border-radius: 4px;"
        "}"
        "QScrollBar::handle:vertical {"
        "    background-color: #602F48;"
        "    border-radius: 4px;"
        "    min-height: 20px;"
        "}"
        );

    QWidget *recordsContainer = new QWidget();
    QVBoxLayout *recordsLayout = new QVBoxLayout(recordsContainer);
    recordsLayout->setContentsMargins(5, 5, 5, 5);
    recordsLayout->setSpacing(10);
    recordsLayout->setAlignment(Qt::AlignTop);

    scrollArea->setWidget(recordsContainer);
    rightLayout->addWidget(scrollArea);







    // === СЛОЙ 3: Левая панель с контентом ===
    QWidget *leftPanel = new QWidget();
    leftPanel->setStyleSheet("QWidget { background: transparent; }");

    // === СЛОЙ ДЛЯ КНОПОК НАВИГАЦИИ (САМЫЙ ВЕРХНИЙ) ===
    QWidget *navigationPanel = new QWidget(centralWidget);
    navigationPanel->setGeometry(0, 0, 68, 800);
    navigationPanel->setStyleSheet("QWidget { background: transparent; }");

    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(0);

    // ПРОВЕРЬТЕ что contentStack создан правильно:
    QStackedWidget *contentStack = new QStackedWidget(leftPanel);
    contentStack->setGeometry(68, 0, 1132, 800); // Должен быть видим

    TutorialOverlay *tutorialOverlay = new TutorialOverlay(contentStack, &window);

    // Создаем и наполняем страницы контентом
    QWidget *profilePage = new QWidget();
    QWidget *addPage = new QWidget();
    QWidget *documentPage = new QWidget();
    QWidget *helpPage = new QWidget();
    QWidget *settingsPage = new QWidget();
    QWidget *exitPage = new QWidget();

    // Добавляем страницы в stacked widget
    contentStack->addWidget(profilePage);    // индекс 0
    contentStack->addWidget(addPage);        // индекс 1
    contentStack->addWidget(documentPage);   // индекс 2
    contentStack->addWidget(helpPage);       // индекс 3
    contentStack->addWidget(settingsPage);   // индекс 4
    contentStack->addWidget(exitPage);       // индекс 5

    // Создаем кнопки навигации
    QPushButton *profileButton = new QPushButton(navigationPanel); // ← ИЗМЕНИТЕ parent
    profileButton->setText("");
    profileButton->setGeometry(9, 13, 50, 50);

    QPushButton *addButton = new QPushButton(navigationPanel); // ← ИЗМЕНИТЕ parent
    addButton->setText("");
    addButton->setGeometry(9, 73, 50, 50);

    QPushButton *documentButton = new QPushButton(navigationPanel); // ← ИЗМЕНИТЕ parent
    documentButton->setText("");
    documentButton->setGeometry(9, 129, 50, 50);

    QPushButton *helpButton = new QPushButton(navigationPanel); // ← ИЗМЕНИТЕ parent
    helpButton->setText("");
    helpButton->setGeometry(9, 185, 50, 50);

    QPushButton *settingsButton = new QPushButton(navigationPanel); // ← ИЗМЕНИТЕ parent
    settingsButton->setText("");
    settingsButton->setGeometry(9, 687, 50, 50);

    QPushButton *exitButton = new QPushButton(navigationPanel); // ← ИЗМЕНИТЕ parent
    exitButton->setText("");
    exitButton->setGeometry(9, 743, 50, 50);

    // === СЛОЙ 4: Полупрозрачное затемняющее изображение (изначально скрыто) ===
    QLabel *overlay = new QLabel(centralWidget);
    overlay->setPixmap(QPixmap(":/images/ADDTEM.png").scaled(1200, 800));
    overlay->setGeometry(68, 0, 1150, 800);
    overlay->setAttribute(Qt::WA_TransparentForMouseEvents); // ← ДОБАВЬТЕ ЭТУ СТРОКУ
    overlay->hide();

    // СЛОЙ Создание addPageForm:
    QWidget *addPageForm = new QWidget(centralWidget);
    addPageForm->setGeometry(74, 0, 526, 800);
    addPageForm->setStyleSheet("QWidget { background: transparent; }");
    addPageForm->hide();
    addPageForm->setAttribute(Qt::WA_TransparentForMouseEvents, false); // Важно!
    addPageForm->raise(); // Поднимаем наверх

    // Функция для обновления стилей кнопок
    auto updateButtonStyles = [profileButton, addButton, documentButton, helpButton, settingsButton, exitButton](int activeIndex) {
        // Сбрасываем все кнопки к обычному состоянию
        profileButton->setStyleSheet(
            "QPushButton {"
            "    border: none;"
            "    background: transparent url(':/images/IkonProf.png') center center no-repeat;"
            "    background-size: 24px 24px;"
            "}"
            "QPushButton:hover {"
            "    background: transparent url(':/images/ProfileIcon_hover.png') center center no-repeat;"
            "    background-size: 24px 24px;"
            "}"
            );

        addButton->setStyleSheet(
            "QPushButton {"
            "    border: none;"
            "    background: transparent url(':/images/PlusCircle.png') center center no-repeat;"
            "    background-size: 24px 24px;"
            "}"
            "QPushButton:hover {"
            "    background: transparent url(':/images/PlusCircle_hover.png') center center no-repeat;"
            "    background-size: 24px 24px;"
            "}"
            );

        documentButton->setStyleSheet(
            "QPushButton {"
            "    border: none;"
            "    background: transparent url(':/images/File.png') center center no-repeat;"
            "    background-size: 24px 24px;"
            "}"
            "QPushButton:hover {"
            "    background: transparent url(':/images/File_hover.png') center center no-repeat;"
            "    background-size: 24px 24px;"
            "}"
            );

        helpButton->setStyleSheet(
            "QPushButton {"
            "    border: none;"
            "    background: transparent url(':/images/HelpCircle.png') center center no-repeat;"
            "    background-size: 24px 24px;"
            "}"
            "QPushButton:hover {"
            "    background: transparent url(':/images/HelpCircle_hover.png') center center no-repeat;"
            "    background-size: 24px 24px;"
            "}"
            );

        settingsButton->setStyleSheet(
            "QPushButton {"
            "    border: none;"
            "    background: transparent url(':/images/Settings.png') center center no-repeat;"
            "    background-size: 26px 26px;"
            "}"
            "QPushButton:hover {"
            "    background: transparent url(':/images/Settings_hover.png') center center no-repeat;"
            "    background-size: 26px 26px;"
            "}"
            );

        exitButton->setStyleSheet(
            "QPushButton {"
            "    border: none;"
            "    background: transparent url(':/images/Power.png') center center no-repeat;"
            "    background-size: 26px 26px;"
            "}"
            "QPushButton:hover {"
            "    background: transparent url(':/images/Power_hover.png') center center no-repeat;"
            "    background-size: 26px 26px;"
            "}"
            );

        // Устанавливаем активное состояние для текущей кнопки
        switch(activeIndex) {
        case 0:
            profileButton->setStyleSheet(
                "QPushButton {"
                "    border: none;"
                "    background: transparent url(':/images/ProfileIcon_hover.png') center center no-repeat;"
                "    background-size: 24px 24px;"
                "}"
                );
            break;
        case 1:
            addButton->setStyleSheet(
                "QPushButton {"
                "    border: none;"
                "    background: transparent url(':/images/PlusCircle_hover.png') center center no-repeat;"
                "    background-size: 24px 24px;"
                "}"
                );
            break;
        case 2:
            documentButton->setStyleSheet(
                "QPushButton {"
                "    border: none;"
                "    background: transparent url(':/images/File_hover.png') center center no-repeat;"
                "    background-size: 24px 24px;"
                "}"
                );
            break;
        case 3:
            helpButton->setStyleSheet(
                "QPushButton {"
                "    border: none;"
                "    background: transparent url(':/images/HelpCircle_hover.png') center center no-repeat;"
                "    background-size: 24px 24px;"
                "}"
                );
            break;
        case 4:
            settingsButton->setStyleSheet(
                "QPushButton {"
                "    border: none;"
                "    background: transparent url(':/images/Settings_hover.png') center center no-repeat;"
                "    background-size: 26px 26px;"
                "}"
                );
            break;
        case 5:
            exitButton->setStyleSheet(
                "QPushButton {"
                "    border: none;"
                "    background: transparent url(':/images/Power_hover.png') center center no-repeat;"
                "    background-size: 26px 26px;"
                "}"
                );
            break;
        }
    };

    QLineEdit *nameInput_ptr = nullptr;
    QLineEdit *specialtyInput_ptr = nullptr;
    QLineEdit *addressInput_ptr = nullptr;
    QLineEdit *phoneInput_ptr = nullptr;
    QLineEdit *budgetInput_ptr = nullptr;
    QLineEdit *paidInput_ptr = nullptr;
    QLineEdit *originalsInput_ptr = nullptr;
    QLineEdit *copiesInput_ptr = nullptr;
    QComboBox *educationFormComboBox_ptr = nullptr;
    QComboBox *additionalComboBox_ptr = nullptr;
    QCheckBox *originalsCheckbox_ptr = nullptr;
    QPushButton *addFormButton_ptr = nullptr;

    // Подключаем сигнал смены страницы из обучения
    QObject::connect(tutorialOverlay, &TutorialOverlay::changePageRequested,
                     [background, updateButtonStyles, overlay, rightPanel, addPageForm](int pageIndex) {
                         switch(pageIndex) {
                         case 0: // Профиль
                             background->setPixmap(QPixmap(":/images/Profile.png").scaled(1200, 800));
                             overlay->hide();
                             addPageForm->hide();
                             rightPanel->setEnabled(true);
                             break;
                         case 1: // AddPage
                             background->setPixmap(QPixmap(":/images/ADD.png").scaled(1200, 800));
                             overlay->show();
                             addPageForm->show();
                             rightPanel->setEnabled(false);
                             break;
                         case 2: // Документы
                             background->setPixmap(QPixmap(":/images/Doc.png").scaled(1200, 800));
                             overlay->hide();
                             addPageForm->hide();
                             rightPanel->setEnabled(true);
                             break;
                         case 3: // Помощь
                             background->setPixmap(QPixmap(":/images/Hepl.png").scaled(1200, 800));
                             overlay->hide();
                             addPageForm->hide();
                             rightPanel->setEnabled(true);
                             break;
                         case 4: // Настройки
                             background->setPixmap(QPixmap(":/images/Settingss.png").scaled(1200, 800));
                             overlay->hide();
                             addPageForm->hide();
                             rightPanel->setEnabled(true);
                             break;
                         case 5: // Exit Page
                             background->setPixmap(QPixmap(":/images/EXIT.png").scaled(1200, 800)); // Временно используем настройки
                             overlay->hide();
                             addPageForm->hide();
                             rightPanel->setEnabled(true);
                             break;
                         }
                         updateButtonStyles(pageIndex);
                     });


    QVBoxLayout *addPageFormLayout = new QVBoxLayout(addPageForm);
    addPageFormLayout->setContentsMargins(0, 0, 0, 0);
    addPageFormLayout->setSpacing(0);

    QWidget *addContentWidget = new QWidget();
    addContentWidget->setFixedSize(526, 800);
    addPageFormLayout->addWidget(addContentWidget);

    QWidget *formContainer = new QWidget(addContentWidget);
    formContainer->setGeometry(0, 0, 526, 800);

    QVBoxLayout *formLayout = new QVBoxLayout(formContainer);
    formLayout->setContentsMargins(11, 85, 17, 0);
    formLayout->setSpacing(20); // Общий отступ между группами полей

    // Поле "Наименование"
    QVBoxLayout *nameFieldLayout = new QVBoxLayout();
    nameFieldLayout->setSpacing(2); // Маленький отступ между меткой и полем
    QLabel *nameLabel = new QLabel("Наименование учебного учреждения");
    nameLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    nameFieldLayout->addWidget(nameLabel);

    QLineEdit *nameInput = new QLineEdit();
    nameInput->setPlaceholderText("Введите наименование учебного учреждения");
    nameInput->setFixedHeight(45);
    nameInput->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 11px;"
        "    font-size: 13px;"
        "    font-weight: medium;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );
    nameFieldLayout->addWidget(nameInput);
    formLayout->addLayout(nameFieldLayout);

    // Поле "Специальность"
    QVBoxLayout *specialtyFieldLayout = new QVBoxLayout();
    specialtyFieldLayout->setSpacing(2);
    QLabel *specialtyLabel = new QLabel("Наименование специальности");
    specialtyLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    specialtyFieldLayout->addWidget(specialtyLabel);

    QLineEdit *specialtyInput = new QLineEdit();
    specialtyInput->setPlaceholderText("Введите наименование специальности");
    specialtyInput->setFixedHeight(45);
    specialtyInput->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 11px;"
        "    font-size: 13px;"
        "    font-weight: medium;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );
    specialtyFieldLayout->addWidget(specialtyInput);
    formLayout->addLayout(specialtyFieldLayout);

    // Поле "Адрес"
    QVBoxLayout *addressFieldLayout = new QVBoxLayout();
    addressFieldLayout->setSpacing(2);
    QLabel *addressLabel = new QLabel("Адрес учебного учреждения");
    addressLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    addressFieldLayout->addWidget(addressLabel);

    QLineEdit *addressInput = new QLineEdit();
    addressInput->setPlaceholderText("Введите адрес учебного учреждения");
    addressInput->setFixedHeight(45);
    addressInput->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 11px;"
        "    font-size: 13px;"
        "    font-weight: medium;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );
    addressFieldLayout->addWidget(addressInput);
    formLayout->addLayout(addressFieldLayout);

    // Поле "Телефон"
    QVBoxLayout *phoneFieldLayout = new QVBoxLayout();
    phoneFieldLayout->setSpacing(2);
    QLabel *phoneLabel = new QLabel("Телефон приемной комиссии");
    phoneLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    phoneFieldLayout->addWidget(phoneLabel);

    QLineEdit *phoneInput = new QLineEdit();
    phoneInput->setPlaceholderText("Введите телефон приемной комиссии");
    phoneInput->setFixedHeight(45);
    phoneInput->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 11px;"
        "    font-size: 13px;"
        "    font-weight: medium;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );
    phoneFieldLayout->addWidget(phoneInput);
    formLayout->addLayout(phoneFieldLayout);

    // Контейнер для полей "Мест на бюджетной основе" и "Мест на платной основе"
    QHBoxLayout *budgetPaidLayout = new QHBoxLayout();
    budgetPaidLayout->setSpacing(15);

    // Поле "Мест на бюджетной основе"
    QVBoxLayout *budgetLayout = new QVBoxLayout();
    budgetLayout->setSpacing(2);
    QLabel *budgetLabel = new QLabel("Мест на бюджетной основе");
    budgetLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    budgetLayout->addWidget(budgetLabel);

    QLineEdit *budgetInput = new QLineEdit();
    budgetInput->setPlaceholderText("Введите количество");
    budgetInput->setFixedHeight(45);
    budgetInput->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 11px;"
        "    font-size: 13px;"
        "    font-weight: medium;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );
    budgetLayout->addWidget(budgetInput);
    budgetPaidLayout->addLayout(budgetLayout);

    // Поле "Мест на платной основе"
    QVBoxLayout *paidLayout = new QVBoxLayout();
    paidLayout->setSpacing(2);
    QLabel *paidLabel = new QLabel("Мест на платной основе");
    paidLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    paidLayout->addWidget(paidLabel);

    QLineEdit *paidInput = new QLineEdit();
    paidInput->setPlaceholderText("Введите количество");
    paidInput->setFixedHeight(45);
    paidInput->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 11px;"
        "    font-size: 13px;"
        "    font-weight: medium;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );
    paidLayout->addWidget(paidInput);
    budgetPaidLayout->addLayout(paidLayout);

    formLayout->addLayout(budgetPaidLayout);

    // Контейнер для полей "Ваше место по оригиналам" и "Ваше место по копиям"
    QHBoxLayout *originalsCopiesLayout = new QHBoxLayout();
    originalsCopiesLayout->setSpacing(15);

    // Поле "Ваше место по оригиналам"
    QVBoxLayout *originalsLayout = new QVBoxLayout();
    originalsLayout->setSpacing(2);
    QLabel *originalsLabel = new QLabel("Ваше место по оригиналам");
    originalsLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    originalsLayout->addWidget(originalsLabel);

    QLineEdit *originalsInput = new QLineEdit();
    originalsInput->setPlaceholderText("Введите место");
    originalsInput->setFixedHeight(45);
    originalsInput->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 11px;"
        "    font-size: 13px;"
        "    font-weight: medium;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );
    originalsLayout->addWidget(originalsInput);
    originalsCopiesLayout->addLayout(originalsLayout);

    // Поле "Ваше место по копиям"
    QVBoxLayout *copiesLayout = new QVBoxLayout();
    copiesLayout->setSpacing(2);
    QLabel *copiesLabel = new QLabel("Ваше место по копиям");
    copiesLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    copiesLayout->addWidget(copiesLabel);

    QLineEdit *copiesInput = new QLineEdit();
    copiesInput->setPlaceholderText("Введите место");
    copiesInput->setFixedHeight(45);
    copiesInput->setStyleSheet(
        "QLineEdit {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 11px;"
        "    font-size: 13px;"
        "    font-weight: medium;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #602F48;"
        "}"
        );
    copiesLayout->addWidget(copiesInput);
    originalsCopiesLayout->addLayout(copiesLayout);

    formLayout->addLayout(originalsCopiesLayout);

    // Контейнер для полей "Форма обучения" и дополнительного поля
    QHBoxLayout *educationFormLayout = new QHBoxLayout();
    educationFormLayout->setSpacing(15);

    // Поле "Форма обучения"
    QVBoxLayout *educationFormFieldLayout = new QVBoxLayout();
    educationFormFieldLayout->setSpacing(2);
    QLabel *educationFormLabel = new QLabel("Форма обучения");
    educationFormLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    educationFormFieldLayout->addWidget(educationFormLabel);

    QComboBox *educationFormComboBox = new QComboBox();
    educationFormComboBox->addItem("Очная");
    educationFormComboBox->addItem("Заочная");
    educationFormComboBox->addItem("Очно-Заочная");
    educationFormComboBox->setFixedHeight(35); // Уменьшил высоту
    educationFormComboBox->setStyleSheet(
        "QComboBox {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 11px;"
        "    font-size: 13px;"
        "    font-weight: medium;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QComboBox::drop-down {"
        "    border: none;"
        "    width: 20px;"
        "}"
        "QComboBox::down-arrow {"
        "    image: none;"
        "    border-left: 5px solid transparent;"
        "    border-right: 5px solid transparent;"
        "    border-top: 5px solid #602F48;"
        "}"
        "QComboBox QAbstractItemView {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    background-color: white;"
        "    selection-background-color: #602F48;"
        "    selection-color: white;"
        "}"
        );
    educationFormFieldLayout->addWidget(educationFormComboBox);
    educationFormLayout->addLayout(educationFormFieldLayout);

    // Дополнительное поле (для второго выбора)
    QVBoxLayout *additionalFieldLayout = new QVBoxLayout();
    additionalFieldLayout->setSpacing(2);
    QLabel *additionalLabel = new QLabel("Статус заявки");
    additionalLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");
    additionalFieldLayout->addWidget(additionalLabel);

    QComboBox *additionalComboBox = new QComboBox();
    additionalComboBox->addItem("Подано");
    additionalComboBox->addItem("В статусе ожидания");
    additionalComboBox->addItem("Принято");
    additionalComboBox->addItem("Отклоненно");
    additionalComboBox->setFixedHeight(35); // Уменьшил высоту
    additionalComboBox->setStyleSheet(
        "QComboBox {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    padding: 0 11px;"
        "    font-size: 13px;"
        "    font-weight: medium;"
        "    color: #602F48;"
        "    background-color: white;"
        "}"
        "QComboBox::drop-down {"
        "    border: none;"
        "    width: 20px;"
        "}"
        "QComboBox::down-arrow {"
        "    image: none;"
        "    border-left: 5px solid transparent;"
        "    border-right: 5px solid transparent;"
        "    border-top: 5px solid #602F48;"
        "}"
        "QComboBox QAbstractItemView {"
        "    border: 2px solid #602F48;"
        "    border-radius: 8px;"
        "    background-color: white;"
        "    selection-background-color: #602F48;"
        "    selection-color: white;"
        "}"
        );
    additionalFieldLayout->addWidget(additionalComboBox);
    educationFormLayout->addLayout(additionalFieldLayout);

    formLayout->addLayout(educationFormLayout);
    // Чекбокс "Оригиналы документов"
    QHBoxLayout *documentsCheckboxLayout = new QHBoxLayout();
    documentsCheckboxLayout->setSpacing(10);

    QCheckBox *originalsCheckbox = new QCheckBox();
    originalsCheckbox->setFixedSize(20, 20);
    originalsCheckbox->setStyleSheet(
        "QCheckBox {"
        "    spacing: 0px;"
        "}"
        "QCheckBox::indicator {"
        "    width: 20px;"
        "    height: 20px;"
        "    border: 2px solid #602F48;"
        "    border-radius: 4px;"
        "    background-color: white;"
        "}"
        "QCheckBox::indicator:checked {"
        "    background-color: #602F48;"
        "    border: 2px solid #602F48;"
        "}"
        "QCheckBox::indicator:checked:hover {"
        "    background-color: #502040;"
        "    border: 2px solid #502040;"
        "}"
        "QCheckBox::indicator:unchecked:hover {"
        "    border: 2px solid #502040;"
        "}"
        );

    QLabel *originalsLabelCheckbox = new QLabel("Оригиналы документов");
    originalsLabelCheckbox->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48;");

    documentsCheckboxLayout->addWidget(originalsCheckbox);
    documentsCheckboxLayout->addWidget(originalsLabelCheckbox);
    documentsCheckboxLayout->addStretch(); // Выравнивание по левому краю

    formLayout->addLayout(documentsCheckboxLayout);

    // Кнопка добавления
    QPushButton *addFormButton = new QPushButton("Создать запись");
    addFormButton->setFixedHeight(50);
    addFormButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 16px;"
        "    font-weight: light;"
        "}"
        "QPushButton:hover {"
        "    background-color: #602F48;"
        "    font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #602F48;"
        "    font-weight: bold;"
        "}"
        );

    nameInput_ptr = nameInput;
    specialtyInput_ptr = specialtyInput;
    addressInput_ptr = addressInput;
    phoneInput_ptr = phoneInput;
    budgetInput_ptr = budgetInput;
    paidInput_ptr = paidInput;
    originalsInput_ptr = originalsInput;
    copiesInput_ptr = copiesInput;
    educationFormComboBox_ptr = educationFormComboBox;
    additionalComboBox_ptr = additionalComboBox;
    originalsCheckbox_ptr = originalsCheckbox;
    addFormButton_ptr = addFormButton;


    QObject::connect(addFormButton, &QPushButton::clicked, [userId, nameInput_ptr, specialtyInput_ptr, addressInput_ptr,
                                                            phoneInput_ptr, budgetInput_ptr, paidInput_ptr, originalsInput_ptr,
                                                            copiesInput_ptr, educationFormComboBox_ptr, additionalComboBox_ptr,
                                                            originalsCheckbox_ptr, recordsLayout, &window,
                                                            &isEditingMode, &currentEditingPostId, &editManager,
                                                            addFormButton_ptr, recordsContainer, scrollArea,
                                                            background, contentStack, updateButtonStyles, overlay,
                                                            rightPanel, addPageForm, navigationPanel]() {

        // Валидация обязательных полей - ИСПРАВЛЕНО: используем указатели
        if (nameInput_ptr->text().isEmpty()) {
            QMessageBox::warning(&window, "Ошибка", "Введите наименование учебного учреждения");
            return;
        }
        if (specialtyInput_ptr->text().isEmpty()) {
            QMessageBox::warning(&window, "Ошибка", "Введите наименование специальности");
            return;
        }

        // Получаем данные из формы - ИСПРАВЛЕНО: используем указатели
        QString organization = nameInput_ptr->text();
        QString speciality = specialtyInput_ptr->text();
        QString address = addressInput_ptr->text();
        QString phone = phoneInput_ptr->text();
        int budgetSeats = budgetInput_ptr->text().isEmpty() ? 0 : budgetInput_ptr->text().toInt();
        int paidSeats = paidInput_ptr->text().isEmpty() ? 0 : paidInput_ptr->text().toInt();
        QString placeOriginal = originalsInput_ptr->text();
        QString placeCopy = copiesInput_ptr->text();

        // Получаем ID из комбобоксов - ИСПРАВЛЕНО: используем указатели
        int formOfStudyId = educationFormComboBox_ptr->currentIndex() + 1;
        int statusId = additionalComboBox_ptr->currentIndex() + 1;
        int documentTypeId = originalsCheckbox_ptr->isChecked() ? 1 : 2;

        bool success = false;

        if (isEditingMode && currentEditingPostId != -1) {
            // РЕДАКТИРОВАНИЕ существующей записи
            success = editManager.updatePost(currentEditingPostId, userId, organization, speciality,
                                             address, phone, budgetSeats, paidSeats, placeOriginal,
                                             placeCopy, formOfStudyId, statusId, documentTypeId);

            if (success) {
                QMessageBox::information(&window, "Успех", "Запись успешно обновлена!");

                // ОБНОВЛЯЕМ существующий элемент в интерфейсе вместо удаления/создания
                for (int i = 0; i < recordsLayout->count(); ++i) {
                    QLayoutItem* item = recordsLayout->itemAt(i);
                    if (item && item->widget()) {
                        QWidget* widget = item->widget();
                        if (widget->property("post_id").toInt() == currentEditingPostId) {
                            // Нашли виджет для обновления - обновляем его содержимое
                            QList<QLabel*> labels = widget->findChildren<QLabel*>();
                            for (QLabel* label : labels) {
                                if (label->text().contains("🎓")) {
                                    label->setText("🎓 " + speciality);
                                } else if (!label->text().contains("📍") &&
                                           !label->text().contains("📞") &&
                                           !label->text().contains("💰") &&
                                           !label->text().contains("💳") &&
                                           !label->text().contains("📄") &&
                                           !label->text().contains("📋") &&
                                           !label->text().contains("🎯") &&
                                           !label->text().contains("📊")) {
                                    // Это название университета
                                    label->setText(organization);
                                } else if (label->text().contains("📍")) {
                                    label->setText("📍 " + address);
                                } else if (label->text().contains("📞")) {
                                    label->setText("📞 " + phone);
                                } else if (label->text().contains("💰")) {
                                    label->setText(QString("💰 Бюджет: %1").arg(budgetSeats));
                                } else if (label->text().contains("💳")) {
                                    label->setText(QString("💳 Платно: %1").arg(paidSeats));
                                } else if (label->text().contains("📄")) {
                                    label->setText(QString("📄 Оригиналы: %1").arg(placeOriginal));
                                } else if (label->text().contains("📋")) {
                                    label->setText(QString("📋 Копии: %1").arg(placeCopy));
                                } else if (label->text().contains("🎯")) {
                                    label->setText("🎯 " + educationFormComboBox_ptr->currentText());
                                } else if (label->text().contains("📊")) {
                                    label->setText("📊 " + additionalComboBox_ptr->currentText());
                                }
                            }
                            break;
                        }
                    }
                }
            } else {
                QMessageBox::warning(&window, "Ошибка", "Не удалось обновить запись");
            }


            // Сбрасываем режим редактирования
            isEditingMode = false;
            currentEditingPostId = -1;

        } else {
            // СОЗДАНИЕ новой записи
            int postId = DatabaseManager::instance().createPost(
                userId, organization, address, statusId, formOfStudyId,
                documentTypeId, phone, placeOriginal, placeCopy,
                paidSeats, budgetSeats, speciality
            );

            if (postId != -1) {
                QMessageBox::information(&window, "Успех", "Запись успешно создана!");

                // Создаем данные для нового элемента - ИСПРАВЛЕНО: используем указатели
                QVariantMap newPostData;
                newPostData["nameoforganization"] = organization;
                newPostData["Speciality"] = speciality;
                newPostData["addressoforg"] = address;
                newPostData["phone"] = phone;
                newPostData["numberofseatsbudget"] = budgetSeats;
                newPostData["numberofseatspaid"] = paidSeats;
                newPostData["placetooriginal"] = placeOriginal;
                newPostData["placetocopy"] = placeCopy;
                newPostData["nameofform"] = educationFormComboBox_ptr->currentText();
                newPostData["nameofstatus"] = additionalComboBox_ptr->currentText();
                newPostData["nameoftype"] = originalsCheckbox_ptr->isChecked() ? "Оригиналы" : "Копии";
                newPostData["posts_id"] = postId;

                createPostRecord(newPostData, recordsLayout, userId, &window,
                                 nameInput_ptr, specialtyInput_ptr, addressInput_ptr, phoneInput_ptr,
                                 budgetInput_ptr, paidInput_ptr, originalsInput_ptr, copiesInput_ptr,
                                 educationFormComboBox_ptr, additionalComboBox_ptr, originalsCheckbox_ptr,
                                 addFormButton_ptr, &isEditingMode, &currentEditingPostId, &editManager,
                                 background, contentStack, updateButtonStyles, overlay, rightPanel,
                                 addPageForm, navigationPanel);
            } else {
                QMessageBox::warning(&window, "Ошибка", "Не удалось создать запись в базе данных");
                return;
            }
        }

        // Очищаем форму (только если не в режиме редактирования или после успешного редактирования)
        // ИСПРАВЛЕНО: используем указатели
        if (!isEditingMode) {
            nameInput_ptr->clear();
            specialtyInput_ptr->clear();
            addressInput_ptr->clear();
            phoneInput_ptr->clear();
            budgetInput_ptr->clear();
            paidInput_ptr->clear();
            originalsInput_ptr->clear();
            copiesInput_ptr->clear();
            educationFormComboBox_ptr->setCurrentIndex(0);
            additionalComboBox_ptr->setCurrentIndex(0);
            originalsCheckbox_ptr->setChecked(false);

            // Возвращаем оригинальный текст кнопки
            addFormButton_ptr->setText("Создать запись");
            addFormButton_ptr->setProperty("isEditing", false);
        }
    });

    formLayout->addWidget(addFormButton);
    formLayout->addStretch();

    // Подключаем кнопки к смене страниц
    QObject::connect(profileButton, &QPushButton::clicked, [background, contentStack, updateButtonStyles, overlay, rightPanel, addPageForm]() {
        background->setPixmap(QPixmap(":/images/Profile.png").scaled(1200, 800));
        contentStack->setCurrentIndex(0);
        updateButtonStyles(0);
        overlay->hide();
        addPageForm->hide(); // СКРЫВАЕМ контейнер с addPage
        rightPanel->setEnabled(true);
    });

    QObject::connect(addButton, &QPushButton::clicked, [background, contentStack, updateButtonStyles, overlay, rightPanel, addPageForm, navigationPanel,
                       &isEditingMode, &currentEditingPostId, addFormButton_ptr,
                       nameInput_ptr, specialtyInput_ptr, addressInput_ptr, phoneInput_ptr, budgetInput_ptr, paidInput_ptr,
                       originalsInput_ptr, copiesInput_ptr, educationFormComboBox_ptr, additionalComboBox_ptr, originalsCheckbox_ptr]() {

        // Сбрасываем режим редактирования
        isEditingMode = false;
        currentEditingPostId = -1;

        // Очищаем форму
        nameInput_ptr->clear();
        specialtyInput_ptr->clear();
        addressInput_ptr->clear();
        phoneInput_ptr->clear();
        budgetInput_ptr->clear();
        paidInput_ptr->clear();
        originalsInput_ptr->clear();
        copiesInput_ptr->clear();
        educationFormComboBox_ptr->setCurrentIndex(0);
        additionalComboBox_ptr->setCurrentIndex(0);
        originalsCheckbox_ptr->setChecked(false);

        // Возвращаем оригинальный текст кнопки
        addFormButton_ptr->setText("Создать запись");
        addFormButton_ptr->setProperty("isEditing", false);

        background->setPixmap(QPixmap(":/images/ADD.png").scaled(1200, 800));
        contentStack->setCurrentIndex(1);
        updateButtonStyles(1);
        overlay->setGeometry(66, 0, 1200, 800);
        overlay->show();
        overlay->raise();
        addPageForm->show();
        addPageForm->raise();
        navigationPanel->raise();
        rightPanel->setEnabled(false);
    });

    QObject::connect(documentButton, &QPushButton::clicked, [background, contentStack, updateButtonStyles, overlay, rightPanel, addPageForm]() {
        background->setPixmap(QPixmap(":/images/Doc.png").scaled(1200, 800));
        contentStack->setCurrentIndex(2);
        updateButtonStyles(2);
        overlay->hide();
        addPageForm->hide(); // СКРЫВАЕМ контейнер с addPage
        rightPanel->setEnabled(true);
    });

    QObject::connect(helpButton, &QPushButton::clicked, [background, contentStack, updateButtonStyles, overlay, rightPanel, addPageForm]() {
        background->setPixmap(QPixmap(":/images/Hepl.png").scaled(1200, 800));
        contentStack->setCurrentIndex(3);
        updateButtonStyles(3);
        overlay->hide();
        addPageForm->hide(); // СКРЫВАЕМ контейнер с addPage
        rightPanel->setEnabled(true);
    });

    QObject::connect(settingsButton, &QPushButton::clicked, [background, contentStack, updateButtonStyles, overlay, rightPanel, addPageForm]() {
        background->setPixmap(QPixmap(":/images/Settingss.png").scaled(1200, 800));
        contentStack->setCurrentIndex(4);
        updateButtonStyles(4);
        overlay->hide();
        addPageForm->hide(); // СКРЫВАЕМ контейнер с addPage
        rightPanel->setEnabled(true);
    });

    QObject::connect(exitButton, &QPushButton::clicked, [background, contentStack, updateButtonStyles, overlay, rightPanel, addPageForm]() {
        background->setPixmap(QPixmap(":/images/EXIT.png").scaled(1200, 800)); // Временно используем фон настроек
        contentStack->setCurrentIndex(5); // 5 - индекс страницы Exit
        updateButtonStyles(5);
        overlay->hide();
        addPageForm->hide();
        rightPanel->setEnabled(true);
    });

    // === ДОБАВЛЯЕМ КОНТЕНТ НА СТРАНИЦЫ ===

    // СЛОЙ Страница профиля
    QVBoxLayout *profileLayout = new QVBoxLayout(profilePage);
    profileLayout->setContentsMargins(0, 0, 0, 0);
    profileLayout->setSpacing(0);

    // Контейнер для аватарки (отдельный)
    QWidget *avatarContainer = new QWidget(profilePage);
    avatarContainer->setGeometry(0, 58, 300, 210); // Ширина 300 для центрирования

    QVBoxLayout *avatarLayout = new QVBoxLayout(avatarContainer);
    avatarLayout->setContentsMargins(0, 0, 0, 0);
    avatarLayout->setSpacing(0);

    // Блок с аватаркой
    QLabel *avatarLabel = new QLabel();
    avatarLabel->setFixedSize(180, 180);
    avatarLabel->setStyleSheet(
        "QLabel {"
        "    border: 6px solid white;"
        "    border-radius: 90px;"  // 50% от 180px = 90px
        "    background-color: #F5F5F5;"
        "    background-position: center;"
        "    background-repeat: no-repeat;"
        "    background-size: cover;"
        "}"
        );

    // УБРАТЬ маску - используем только CSS
    // Загружаем аватар из БД
    updateAvatarInProfile(avatarLabel, userId);

    avatarLayout->addWidget(avatarLabel);
    avatarLayout->setAlignment(avatarLabel, Qt::AlignHCenter | Qt::AlignVCenter);

    // Рамка поверх аватарки
    QLabel *frameLabel = new QLabel(avatarContainer); // Родитель - avatarContainer
    frameLabel->setFixedSize(210, 210);
    frameLabel->setStyleSheet(
        "QLabel {"
        "    background-image: url(':/images/Circle.png');"
        "    background-position: center;"
        "    background-repeat: no-repeat;"
        "    background-size: cover;"
        "    border: none;"
        "}"
        );
    frameLabel->setAlignment(Qt::AlignCenter);
    // Позиционируем рамку поверх аватарки
    frameLabel->setGeometry(44, 0, 200, 200); // (300-160)/2 = 70 для центрирования по x

    // Отдельный контейнер для имени пользователя
    QWidget *usernameContainer = new QWidget(profilePage);
    usernameContainer->setGeometry(0, 270, 290, 30); // Позиционирование под аватаркой

    QVBoxLayout *usernameLayout = new QVBoxLayout(usernameContainer);
    usernameLayout->setContentsMargins(0, 0, 0, 0);
    usernameLayout->setSpacing(0);

    // Имя пользователя
    QLabel *usernameLabel = new QLabel("Username"); // Текст будет заменяться из БД
    usernameLabel->setStyleSheet("font-size: 25px; font-weight: bold; color: #602F48; text-align: center;");
    usernameLabel->setAlignment(Qt::AlignCenter);
    usernameLabel->setText(username);
    usernameLayout->addWidget(usernameLabel);
    usernameLayout->setAlignment(usernameLabel, Qt::AlignHCenter | Qt::AlignVCenter); // Центрирование по горизонтали и вертикали

    // Контейнер для статистики (невидимый)
    QWidget *statsContainer = new QWidget(profilePage);
    statsContainer->setGeometry(24, 330, 300, 150);

    QVBoxLayout *statsLayout = new QVBoxLayout(statsContainer);
    statsLayout->setContentsMargins(0, 0, 0, 0);
    statsLayout->setSpacing(25);

    // Общее количество заявок (строка 1)
    QHBoxLayout *totalLayout = new QHBoxLayout();
    totalLayout->setSpacing(10);
    QLabel *totalValue = new QLabel(userStats["totalPosts"].toString()); // ← используем существующую userStats
    totalValue->setStyleSheet("font-size: 24px; font-weight: bold; color: #602F48;");
    QLabel *totalLabel = new QLabel("Количество заявок\nна обучение");
    totalLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48; line-height: 1.2;");
    totalLayout->addWidget(totalValue);
    totalLayout->addWidget(totalLabel);
    totalLayout->addStretch();
    statsLayout->addLayout(totalLayout);

    // Бюджетные места (строка 2)
    QHBoxLayout *budgetStatsLayout = new QHBoxLayout();
    budgetStatsLayout->setSpacing(10);
    QLabel *budgetStatsValue = new QLabel(userStats["totalBudgetSeats"].toString()); // ← используем существующую userStats
    budgetStatsValue->setStyleSheet("font-size: 24px; font-weight: bold; color: #602F48;");
    QLabel *budgetStatsLabel = new QLabel("Количество мест на\nбюджетной основе");
    budgetStatsLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48; line-height: 1.2;");
    budgetStatsLayout->addWidget(budgetStatsValue);
    budgetStatsLayout->addWidget(budgetStatsLabel);
    budgetStatsLayout->addStretch();
    statsLayout->addLayout(budgetStatsLayout);

    // Платные места (строка 3)
    QHBoxLayout *paidStatsLayout = new QHBoxLayout();
    paidStatsLayout->setSpacing(10);
    QLabel *paidStatsValue = new QLabel(userStats["totalPaidSeats"].toString()); // ← используем существующую userStats
    paidStatsValue->setStyleSheet("font-size: 24px; font-weight: bold; color: #602F48;");
    QLabel *paidStatsLabel = new QLabel("Количество мест на\nплатной основе");
    paidStatsLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #602F48; line-height: 1.2;");
    paidStatsLayout->addWidget(paidStatsValue);
    paidStatsLayout->addWidget(paidStatsLabel);
    paidStatsLayout->addStretch();
    statsLayout->addLayout(paidStatsLayout);

    // Страница добавления
    QVBoxLayout *addPageLayout = new QVBoxLayout(addPage);
    addPageLayout->setContentsMargins(0, 0, 0, 0);
    addPageLayout->setSpacing(0);

    QLabel *emptyLabel = new QLabel(""); // Пустая страница
    addPageLayout->addWidget(emptyLabel);


    // Страница документов
    QVBoxLayout *documentsPageLayout = new QVBoxLayout(documentPage);
    documentsPageLayout->setContentsMargins(0, 0, 0, 0);
    documentsPageLayout->setSpacing(0);
    documentPage->setStyleSheet("background: transparent;");

    // Основной контейнер для всей страницы документов
    QWidget *documentsMainContainer = new QWidget();
    documentsMainContainer->setFixedWidth(280);
    documentsMainContainer->setStyleSheet("background: transparent;");
    QVBoxLayout *documentsMainLayout = new QVBoxLayout(documentsMainContainer);
    documentsMainLayout->setContentsMargins(26, 60, 0, 20);
    documentsMainLayout->setSpacing(20);

    // Область прокрутки для документов
    QScrollArea *documentsScrollAreaPage = new QScrollArea();
    documentsScrollAreaPage->setWidgetResizable(false);
    documentsScrollAreaPage->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    documentsScrollAreaPage->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    documentsScrollAreaPage->setFixedSize(244, 600);
    documentsScrollAreaPage->setStyleSheet(
        "QScrollArea {"
        "    border: none;"
        "    background-color: transparent;"
        "}"
        "QScrollBar:vertical {"
        "    background-color: rgba(233, 236, 239, 150);"
        "    width: 6px;"
        "    border-radius: 3px;"
        "    margin: 0px;"
        "}"
        "QScrollBar::handle:vertical {"
        "    background-color: #602F48;"
        "    border-radius: 3px;"
        "    min-height: 20px;"
        "}"
        );

    // Контейнер для контента
    QWidget *documentsContentContainer = new QWidget();
    documentsContentContainer->setFixedWidth(228);
    documentsContentContainer->setStyleSheet("background: transparent;");
    QVBoxLayout *documentsContentLayout = new QVBoxLayout(documentsContentContainer);
    documentsContentLayout->setContentsMargins(0, 0, 6, 0);
    documentsContentLayout->setSpacing(20);
    documentsContentLayout->setAlignment(Qt::AlignTop);

    // === ЗАГРУЗКА ДОКУМЕНТОВ ===
    bool hasDocuments = false;

    // Загружаем реальные документы из БД
    for (const QVariantMap& document : userDocuments) {
        int documentId = document["documentlibrary_id"].toInt();
        QString documentName = document["nameofdocument"].toString();

        // Создаем виджет документа
        DocumentWidget *docWidget = new DocumentWidget(documentId, documentName, &window);
        docWidget->setProperty("documentId", documentId);

        // Подключаем сигналы
        QObject::connect(docWidget, &DocumentWidget::documentNameChanged,
                         [documentId](int docId, const QString& newName) {
                             DatabaseManager::instance().updateDocumentName(docId, newName);
                         });

        documentsContentLayout->addWidget(docWidget);
        hasDocuments = true;
    }

    // Если документов нет - показываем пустое состояние
    if (!hasDocuments) {
        QWidget *emptyContainer = new QWidget();
        emptyContainer->setFixedHeight(200);
        emptyContainer->setStyleSheet("background: transparent;");
        QVBoxLayout *emptyLayout = new QVBoxLayout(emptyContainer);
        emptyLayout->setContentsMargins(0, 50, 0, 0);
        emptyLayout->setSpacing(30);
        emptyLayout->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

        QLabel *emptyLabel = new QLabel("документов пока нет");
        emptyLabel->setStyleSheet("font-size: 18px; color: #602F48; text-align: center;");
        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLayout->addWidget(emptyLabel);

        documentsContentLayout->addWidget(emptyContainer);
        emptyContainer->setProperty("isEmptyPlaceholder", true);
    }

    // Расчет высоты контента
    int contentHeight = 0;
    for (int i = 0; i < documentsContentLayout->count(); ++i) {
        QWidget *widget = documentsContentLayout->itemAt(i)->widget();
        if (widget) {
            contentHeight += widget->height() + documentsContentLayout->spacing();
        }
    }
    documentsContentContainer->setFixedHeight(contentHeight);

    // Устанавливаем контейнер в скролл область
    documentsScrollAreaPage->setWidget(documentsContentContainer);
    documentsMainLayout->addWidget(documentsScrollAreaPage);

    // Кнопка добавления нового документа
    QPushButton *addNewDocButton = new QPushButton("добавить документ");
    addNewDocButton->setFixedSize(200, 40);
    addNewDocButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "    font-weight: light;"
        "}"
        "QPushButton:hover {"
        "    background-color: #502040;"
        "    font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #402030;"
        "    font-weight: bold;"
        "}"
        );

    // Контейнер для кнопки
    QHBoxLayout *buttonContainerLayout = new QHBoxLayout();
    buttonContainerLayout->addStretch();
    buttonContainerLayout->addWidget(addNewDocButton);
    buttonContainerLayout->addStretch();

    QObject::connect(addNewDocButton, &QPushButton::clicked, [userId, documentsContentLayout, documentsContentContainer, userDocuments, &window]() {
        // Удаляем надпись "документов пока нет", если она есть
        if (documentsContentLayout->count() > 0) {
            QLayoutItem* firstItem = documentsContentLayout->itemAt(0);
            if (firstItem && firstItem->widget() && firstItem->widget()->property("isEmptyPlaceholder").toBool()) {
                delete firstItem->widget();
            }
        }

        // Создаем новый документ в БД
        int documentId = DatabaseManager::instance().createDocument(userId, "Новый документ");

        if (documentId != -1) {
            // Создаем виджет документа
            DocumentWidget *docWidget = new DocumentWidget(documentId, "Новый документ", &window);
            docWidget->setProperty("documentId", documentId);

            // Подключаем сигналы
            QObject::connect(docWidget, &DocumentWidget::documentNameChanged,
                             [documentId](int docId, const QString& newName) {
                                 DatabaseManager::instance().updateDocumentName(docId, newName);
                             });

            // Обработчик удаления документа
            QObject::connect(docWidget, &DocumentWidget::documentDeleted,
                             [documentsContentLayout, documentsContentContainer, &window](int documentId) {
                                 // Находим и удаляем виджет документа
                                 for (int i = 0; i < documentsContentLayout->count(); ++i) {
                                     QLayoutItem* item = documentsContentLayout->itemAt(i);
                                     if (item && item->widget()) {
                                         DocumentWidget* widget = qobject_cast<DocumentWidget*>(item->widget());
                                         if (widget && widget->property("documentId").toInt() == documentId) {
                                             documentsContentLayout->removeWidget(widget);
                                             widget->deleteLater();
                                             break;
                                         }
                                     }
                                 }

                                 // Если документов не осталось - показываем надпись
                                 if (documentsContentLayout->count() == 0) {
                                     QWidget *emptyContainer = new QWidget();
                                     emptyContainer->setFixedHeight(200);
                                     emptyContainer->setProperty("isEmptyPlaceholder", true);
                                     QVBoxLayout *emptyLayout = new QVBoxLayout(emptyContainer);
                                     emptyLayout->setContentsMargins(0, 50, 0, 0);
                                     emptyLayout->setSpacing(30);
                                     emptyLayout->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

                                     QLabel *emptyLabel = new QLabel("документов пока нет");
                                     emptyLabel->setStyleSheet("font-size: 18px; color: #602F48; text-align: center;");
                                     emptyLabel->setAlignment(Qt::AlignCenter);
                                     emptyLayout->addWidget(emptyLabel);

                                     documentsContentLayout->addWidget(emptyContainer);
                                 }

                                 // Обновляем высоту контейнера
                                 QTimer::singleShot(100, [documentsContentContainer, documentsContentLayout]() {
                                     int contentHeight = 0;
                                     for (int i = 0; i < documentsContentLayout->count(); ++i) {
                                         QLayoutItem* item = documentsContentLayout->itemAt(i);
                                         if (item && item->widget()) {
                                             contentHeight += item->widget()->minimumHeight() + documentsContentLayout->spacing();
                                         }
                                     }
                                     contentHeight += 20;
                                     documentsContentContainer->setFixedHeight(qMax(400, contentHeight));
                                 });
                             });

            documentsContentLayout->addWidget(docWidget);

            // Обновляем высоту контейнера
            QTimer::singleShot(100, [documentsContentContainer, documentsContentLayout]() {
                int contentHeight = 0;
                for (int i = 0; i < documentsContentLayout->count(); ++i) {
                    QLayoutItem* item = documentsContentLayout->itemAt(i);
                    if (item && item->widget()) {
                        contentHeight += item->widget()->height() + documentsContentLayout->spacing();
                    }
                }
                documentsContentContainer->setFixedHeight(qMax(300, contentHeight));
            });
        } else {
            // СТИЛИЗОВАННЫЙ QMessageBox ДЛЯ ОШИБКИ
            QMessageBox errorBox(&window);
            errorBox.setWindowTitle("Ошибка");
            errorBox.setText("Не удалось создать документ");
            errorBox.setIcon(QMessageBox::Warning);
            errorBox.setStyleSheet(
                "QMessageBox {"
                "    background-color: white;"
                "    color: #602F48;"
                "    border: 2px solid #602F48;"
                "    border-radius: 10px;"
                "}"
                "QMessageBox QLabel {"
                "    color: #602F48 !important;"
                "    font-size: 14px;"
                "    font-weight: bold;"
                "}"
                "QMessageBox QPushButton {"
                "    background-color: #602F48;"
                "    color: white;"
                "    border: none;"
                "    border-radius: 6px;"
                "    padding: 8px 16px;"
                "    font-size: 14px;"
                "    font-weight: bold;"
                "    min-width: 80px;"
                "}"
                "QMessageBox QPushButton:hover {"
                "    background-color: #502040;"
                "}"
                );
            errorBox.exec();
        }
    });

    documentsMainLayout->addLayout(buttonContainerLayout);
    documentsPageLayout->addWidget(documentsMainContainer);

    // СЛОЙ Страница помощи
    QVBoxLayout *helpLayout = new QVBoxLayout(helpPage);
    helpLayout->setContentsMargins(0, 0, 0, 0);
    helpLayout->setSpacing(0);

    // Контейнер для текста помощи
    QWidget *helpTextContainer = new QWidget(helpPage);
    helpTextContainer->setGeometry(0, 0, 300, 250); // Центрирование по вертикали

    QVBoxLayout *helpTextLayout = new QVBoxLayout(helpTextContainer);
    helpTextLayout->setContentsMargins(10, 0, 20, 0); // Отступы по бокам для лучшего чтения
    helpTextLayout->setSpacing(15);

    // Первая строка "Уважаемый пользователь" (жирная)
    QLabel *greetingLabel = new QLabel("Уважаемый пользователь");
    greetingLabel->setStyleSheet("font-size: 17px; font-weight: bold; color: #602F48; text-align: left; line-height: 1.2;");
    greetingLabel->setAlignment(Qt::AlignLeft);
    greetingLabel->setWordWrap(true);
    helpTextLayout->addWidget(greetingLabel);

    // Основной текст (обычный)
    QLabel *helpTextLabel = new QLabel(
        "Если у вас возникли трудности\n"
        "при использовании приложения,\n"
        "вы всегда можете повторно\n"
        "пройти обучение в этой вкладке"
        );
    helpTextLabel->setStyleSheet("font-size: 16px; font-weight: regular; color: #602F48; text-align: left; line-height: 1.3;");
    helpTextLabel->setAlignment(Qt::AlignLeft);
    helpTextLabel->setWordWrap(true);
    helpTextLayout->addWidget(helpTextLabel);

    helpTextLayout->setAlignment(Qt::AlignHCenter | Qt::AlignVCenter);

    // Контейнер для кнопки (позиционирование под текстом)
    QWidget *buttonContainer = new QWidget(helpPage);
    buttonContainer->setGeometry(20, 203, 238, 60); // Центрирование по горизонтали

    QVBoxLayout *buttonLayout = new QVBoxLayout(buttonContainer);
    buttonLayout->setContentsMargins(0, 0, 0, 0);
    buttonLayout->setSpacing(0);

    // Кнопка "Пройти обучение"
    QPushButton *tutorialButton = new QPushButton("Пройти обучение");
    tutorialButton->setFixedSize(238, 50);
    tutorialButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 16px;"
        "    font-weight: light;"
        "}"
        "QPushButton:hover {"
        "    background-color: #602F48;"
        "    font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #602F48;"
        "    font-weight: bold;"
        "}"
        );

    // Подключение слота для кнопки обучения
    QObject::connect(tutorialButton, &QPushButton::clicked, [tutorialOverlay, background, updateButtonStyles]() {
        background->setPixmap(QPixmap(":/images/Profile.png").scaled(1200, 800));
        updateButtonStyles(0);
        tutorialOverlay->startTutorial();
    });

    buttonLayout->addWidget(tutorialButton);
    buttonLayout->setAlignment(tutorialButton, Qt::AlignHCenter | Qt::AlignVCenter);



    // Страница настроек
    settingsPage->setFixedSize(280, 800); // Фиксированный размер как у других страниц

    QVBoxLayout *settingsLayout = new QVBoxLayout(settingsPage);
    settingsLayout->setContentsMargins(26, 100, 26, 0); // Такие же отступы как у профиля
    settingsLayout->setSpacing(30);
    settingsLayout->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

    // Кнопка изменения аватарки
    QPushButton *changeAvatarButton = new QPushButton("Изменить аватар");
    changeAvatarButton->setFixedSize(200, 50); // Стандартный размер
    changeAvatarButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 16px;"
        "    font-weight: light;"
        "}"
        "QPushButton:hover {"
        "    background-color: #502040;"
        "    font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #402030;"
        "}"
        );

    // Обработчик кнопки изменения аватарки
    QObject::connect(changeAvatarButton, &QPushButton::clicked, [userId, avatarLabel, &window]() {
        qDebug() << "=== AVATAR CHANGE PROCESS START ===";
        qDebug() << "Change avatar button clicked for user:" << userId;

        // Открываем диалог выбора файла
        QString filePath = QFileDialog::getOpenFileName(&window,
            "Выберите изображение",
            QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
            "Images (*.png *.jpg *.jpeg *.bmp *.gif)"
        );

        if (!filePath.isEmpty()) {
            qDebug() << "Selected file:" << filePath;
            QFile file(filePath);
            if (file.open(QIODevice::ReadOnly)) {
                QByteArray imageData = file.readAll();
                file.close();

                qDebug() << "File read successfully, size:" << imageData.size();

                // Проверяем размер файла (максимум 2MB)
                if (imageData.size() > 2 * 1024 * 1024) {
                    QMessageBox::warning(&window, "Ошибка", "Размер файла не должен превышать 2MB");
                    return;
                }

                // Загружаем изображение для проверки
                QPixmap pixmap;
                if (!pixmap.loadFromData(imageData)) {
                    QMessageBox::warning(&window, "Ошибка", "Неверный формат изображения");
                    return;
                }

                qDebug() << "Image loaded successfully from file, size:" << pixmap.size();
                qDebug() << "Saving to DB...";

                // Сохраняем в БД
                bool success = DatabaseManager::instance().updateUserAvatar(userId, imageData);
                qDebug() << "Database save result:" << success;

                if (success) {
                    QMessageBox::information(&window, "Успех", "Аватар успешно обновлен!");
                    qDebug() << "Avatar saved to DB successfully";

                    // Обновляем аватар в интерфейсе профиля
                    updateAvatarInProfile(avatarLabel, userId);
                    qDebug() << "Avatar updated in UI";

                } else {
                    QMessageBox::warning(&window, "Ошибка", "Не удалось обновить аватар в базе данных");
                    qDebug() << "Failed to save avatar to DB";

                    // Проверим структуру БД
                    qDebug() << "Checking database structure...";
                }
            } else {
                QMessageBox::warning(&window, "Ошибка", "Не удалось открыть файл");
                qDebug() << "Failed to open file:" << file.errorString();
            }
        } else {
            qDebug() << "No file selected";
        }
        qDebug() << "=== AVATAR CHANGE PROCESS END ===";
    });

    // Кнопка изменения имени пользователя
    QPushButton *changeUsernameButton = new QPushButton("Изменить имя");
    changeUsernameButton->setFixedSize(200, 50);
    changeUsernameButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 16px;"
        "    font-weight: light;"
        "}"
        "QPushButton:hover {"
        "    background-color: #502040;"
        "    font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #402030;"
        "}"
        );

    // Кнопка изменения пароля
    QPushButton *changePasswordButton = new QPushButton("Изменить пароль");
    changePasswordButton->setFixedSize(200, 50);
    changePasswordButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 16px;"
        "    font-weight: light;"
        "}"
        "QPushButton:hover {"
        "    background-color: #502040;"
        "    font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #402030;"
        "}"
        );

    // Кнопка изменения имени пользователя
    QObject::connect(changeUsernameButton, &QPushButton::clicked, [userId, usernameLabel, &window]() {
        bool ok;
        QString newUsername = QInputDialog::getText(&window, "Изменение имени",
                                                    "Введите новое имя пользователя:",
                                                    QLineEdit::Normal,
                                                    usernameLabel->text(), &ok);
        if (ok && !newUsername.isEmpty()) {
            if (newUsername != usernameLabel->text()) {
                if (DatabaseManager::instance().updateUsername(userId, newUsername)) {
                    usernameLabel->setText(newUsername);

                    // Обновляем сохраненные credentials если они есть
                    QSettings settings("YourCompany", "EntrantsDiary");
                    if (settings.value("rememberMe", false).toBool()) {
                        QString savedPassword = settings.value("password").toString();
                        settings.setValue("username", newUsername);
                        settings.setValue("password", savedPassword);
                    }

                    QMessageBox::information(&window, "Успех", "Имя пользователя изменено");
                } else {
                    QMessageBox::warning(&window, "Ошибка", "Не удалось изменить имя");
                }
            }
        }
    });

    // Кнопка изменения пароля
    QObject::connect(changePasswordButton, &QPushButton::clicked, [userId, &window]() {
        bool ok;
        QString newPassword = QInputDialog::getText(&window, "Изменение пароля",
                                                    "Введите новый пароль:",
                                                    QLineEdit::Password,
                                                    "", &ok);
        if (ok && !newPassword.isEmpty()) {
            if (newPassword.length() < 6) {
                QMessageBox::warning(&window, "Ошибка", "Пароль должен содержать минимум 6 символов");
                return;
            }

            QString confirmPassword = QInputDialog::getText(&window, "Подтверждение пароля",
                                                            "Подтвердите новый пароль:",
                                                            QLineEdit::Password,
                                                            "", &ok);
            if (ok && newPassword == confirmPassword) {
                if (DatabaseManager::instance().updatePassword(userId, newPassword)) {
                    // Обновляем сохраненные credentials если они есть
                    QSettings settings("YourCompany", "EntrantsDiary");
                    if (settings.value("rememberMe", false).toBool()) {
                        QString savedUsername = settings.value("username").toString();
                        settings.setValue("username", savedUsername);
                        settings.setValue("password", newPassword); // Сохраняем новый пароль
                    }

                    QMessageBox::information(&window, "Успех", "Пароль изменен");
                } else {
                    QMessageBox::warning(&window, "Ошибка", "Не удалось изменить пароль");
                }
            } else {
                QMessageBox::warning(&window, "Ошибка", "Пароли не совпадают");
            }
        }
    });


    settingsLayout->addWidget(changeAvatarButton);
    settingsLayout->addWidget(changeUsernameButton);
    settingsLayout->addWidget(changePasswordButton);
    settingsLayout->addStretch();

    // Страница выхода
    exitPage->setFixedSize(280, 800);
    QVBoxLayout *exitLayout = new QVBoxLayout(exitPage);
    exitLayout->setContentsMargins(26, 100, 26, 0);
    exitLayout->setSpacing(30);
    exitLayout->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

    // Кнопка выхода из приложения
    QPushButton *exitAppButton = new QPushButton("Выйти из приложения");
    exitAppButton->setFixedSize(200, 50);
    exitAppButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 16px;"
        "    font-weight: light;"
        "}"
        "QPushButton:hover {"
        "    background-color: #502040;"
        "    font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #402030;"
        "}"
        );
    QObject::connect(exitAppButton, &QPushButton::clicked, &app, &QApplication::quit);

    // Кнопка выхода из аккаунта
    QPushButton *logoutButton = new QPushButton("Выйти из аккаунта");
    logoutButton->setFixedSize(200, 50);
    logoutButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 16px;"
        "    font-weight: light;"
        "}"
        "QPushButton:hover {"
        "    background-color: #502040;"
        "    font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #402030;"
        "}"
        );
    QObject::connect(logoutButton, &QPushButton::clicked, [&window, &app]() {
        QMessageBox::StandardButton reply = QMessageBox::question(&window,
            "Подтверждение",
            "Вы уверены, что хотите выйти из аккаунта?",
            QMessageBox::Yes | QMessageBox::No
        );

        if (reply == QMessageBox::Yes) {
            // Очищаем сохраненные credentials
            QSettings settings("YourCompany", "EntrantsDiary");
            settings.clear();

            // Закрываем приложение с кодом перезапуска
            QTimer::singleShot(100, [&app]() {
                app.exit(1001); // Используем произвольный код для перезапуска
            });
        }
    });

    exitLayout->addWidget(exitAppButton);
    exitLayout->addWidget(logoutButton);
    exitLayout->addStretch();

    // Устанавливаем начальную страницу и стиль
    contentStack->setCurrentIndex(0);
    updateButtonStyles(0);

    for (const QVariantMap& post : userPosts) {
        createPostRecord(post, recordsLayout, userId, &window,
                         nameInput_ptr, specialtyInput_ptr, addressInput_ptr, phoneInput_ptr,
                         budgetInput_ptr, paidInput_ptr, originalsInput_ptr, copiesInput_ptr,
                         educationFormComboBox_ptr, additionalComboBox_ptr, originalsCheckbox_ptr,
                         addFormButton_ptr, &isEditingMode, &currentEditingPostId, &editManager,
                         background, contentStack, updateButtonStyles, overlay, rightPanel,
                         addPageForm, navigationPanel);
    }

    // Самый нижний - фон
    background->lower();
    // Затем панели в layout
    rightPanel->raise();
    leftPanel->raise();
    // Затем overlay (перекрывает все)
    overlay->raise();
    // Затем форма добавления (поверх overlay)
    addPageForm->raise();
    // Самый верхний - кнопки навигации
    navigationPanel->raise();


    // ДОБАВЛЯЕМ ПАНЕЛИ В ГЛАВНЫЙ LAYOUT
    mainLayout->addWidget(leftPanel);
    mainLayout->addWidget(rightPanel);
    navigationPanel->show();
    navigationPanel->raise();

    if (isNewUser) {
        QTimer::singleShot(500, [tutorialOverlay, background, updateButtonStyles]() {
            background->setPixmap(QPixmap(":/images/Profile.png").scaled(1200, 800));
            updateButtonStyles(0);
            tutorialOverlay->startTutorial();
        });
    }

    window.show();

    return app.exec();
}

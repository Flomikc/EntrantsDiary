#include "documentwidget.h"
#include <QScrollArea>
#include <QFileDialog>
#include <QStandardPaths>
#include <QFileInfo>
#include <QMessageBox>
#include <QTimer>
#include <QDir>
#include <QBuffer>
#include <QEvent>
#include <QRegularExpression>
#include <QProcess>
#include <QAbstractButton>
#include <QPushButton>

DocumentWidget::DocumentWidget(int documentId, const QString& documentName, QWidget *parent)
    : QWidget(parent), m_documentId(documentId)
{
    setupUI();
    updateDocumentName(documentName);
    loadExistingPhotos();

    // ФИКСИРОВАННАЯ ШИРИНА
    setFixedWidth(218);
}

void DocumentWidget::setupUI()
{
    // Убираем стиль с основного виджета
    setStyleSheet("background: transparent;");

    // Создаем контейнер с рамкой
    QWidget *frameContainer = new QWidget(this);
    frameContainer->setFixedWidth(218);
    frameContainer->setMinimumHeight(150);
    frameContainer->setMaximumHeight(300);
    frameContainer->setStyleSheet(
        "QWidget {"
        "    background-color: white;"
        "    border-radius: 12px;"
        "    border: 1px solid #602F48;"
        "}"
    );

    // Layout для основного виджета
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(frameContainer);

    // Layout для контейнера с рамкой
    QVBoxLayout *frameLayout = new QVBoxLayout(frameContainer);
    frameLayout->setContentsMargins(15, 15, 15, 15);
    frameLayout->setSpacing(10);

    // Верхняя строка с названием и кнопкой скачивания
    QHBoxLayout *headerLayout = new QHBoxLayout();
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(4);

    // Название документа
    m_nameLabel = new QLabel();
    m_nameLabel->setStyleSheet(
        "QLabel {"
        "    font-size: 16px;"
        "    font-weight: bold;"
        "    color: #602F48;"
        "    background: transparent;"
        "}"
    );
    m_nameLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_nameLabel->setWordWrap(true);
    m_nameLabel->setMinimumHeight(20);
    m_nameLabel->installEventFilter(this);

    m_nameEdit = new QLineEdit();
    m_nameEdit->setStyleSheet(
        "QLineEdit {"
        "    font-size: 16px;"
        "    font-weight: bold;"
        "    color: #602F48;"
        "    border: 1px solid #602F48;"
        "    border-radius: 4px;"
        "    padding: 2px 4px;"
        "    background-color: white;"
        "}"
    );
    m_nameEdit->setVisible(false);
    connect(m_nameEdit, &QLineEdit::editingFinished, this, &DocumentWidget::onFinishEditing);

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
        "    background-color: #502040;"
        "    font-weight: bold;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #402030;"
        "    font-weight: bold;"
        "}"
    );
    connect(downloadButton, &QPushButton::clicked, this, &DocumentWidget::onDownloadClicked);

    headerLayout->addWidget(m_nameLabel, 1);
    headerLayout->addWidget(m_nameEdit, 1);
    headerLayout->addWidget(downloadButton);

    frameLayout->addLayout(headerLayout);

    // Линия-разделитель
    QFrame *line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    line->setStyleSheet("background-color: #602F48;");
    line->setFixedHeight(2);
    frameLayout->addWidget(line);

    // Контейнер для списка фотографий
    m_photosContainer = new QWidget();
    m_photosLayout = new QVBoxLayout(m_photosContainer);
    m_photosLayout->setContentsMargins(0, 5, 0, 5);
    m_photosLayout->setSpacing(8);
    m_photosLayout->setAlignment(Qt::AlignTop);

    frameLayout->addWidget(m_photosContainer);

    // Кнопка "Добавить фотографию"
    m_addPhotoButton = new QPushButton("Добавить фотографию");
    m_addPhotoButton->setFixedHeight(35);
    m_addPhotoButton->setStyleSheet(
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
    connect(m_addPhotoButton, &QPushButton::clicked, this, &DocumentWidget::onAddPhotoClicked);
    frameLayout->addWidget(m_addPhotoButton);

    // Кнопка "Удалить документ"
    m_deleteDocumentButton = new QPushButton("Удалить документ");
    m_deleteDocumentButton->setFixedHeight(35);
    m_deleteDocumentButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #602F48;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 8px;"
        "    font-size: 13px;"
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
    connect(m_deleteDocumentButton, &QPushButton::clicked, this, &DocumentWidget::onDeleteDocumentClicked);
    frameLayout->addWidget(m_deleteDocumentButton);
}


bool DocumentWidget::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == m_nameLabel && event->type() == QEvent::MouseButtonDblClick) {
        onEditName();
        return true;
    }
    return QWidget::eventFilter(obj, event);
}

void DocumentWidget::onEditName()
{
    m_nameLabel->setVisible(false);
    m_nameEdit->setText(m_nameLabel->text());
    m_nameEdit->setVisible(true);
    m_nameEdit->setFocus();
    m_nameEdit->selectAll();
}

void DocumentWidget::onFinishEditing()
{
    QString newName = m_nameEdit->text().trimmed();
    if (!newName.isEmpty() && newName != m_nameLabel->text()) {
        m_nameLabel->setText(newName);
        emit documentNameChanged(m_documentId, newName);
    }

    m_nameEdit->setVisible(false);
    m_nameLabel->setVisible(true);
}

void DocumentWidget::onAddPhotoClicked()
{
    QString filePath = QFileDialog::getOpenFileName(this,
                                                    "Выберите фотографию",
                                                    QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
                                                    "Images (*.png *.jpg *.jpeg *.bmp *.gif)"
                                                    );

    if (!filePath.isEmpty()) {
        QFile file(filePath);
        if (file.open(QIODevice::ReadOnly)) {
            QByteArray imageData = file.readAll();
            file.close();

            // Сохраняем в БД
            if (DatabaseManager::instance().addDocumentPhoto(m_documentId, imageData, "")) {
                // Обновляем интерфейс
                loadExistingPhotos();
            } else {
                QMessageBox msgBox(this);
                msgBox.setWindowTitle("Ошибка");
                msgBox.setText("Не удалось добавить фотографию. Возможно, все слоты заняты.");
                msgBox.setIcon(QMessageBox::Warning);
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
                msgBox.exec();
            }
        } else {
            QMessageBox msgBox(this);
            msgBox.setWindowTitle("Ошибка");
            msgBox.setText("Не удалось открыть файл");
            msgBox.setIcon(QMessageBox::Critical);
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
            msgBox.exec();
        }
    }
}

void DocumentWidget::onDeletePhotoClicked(int photoIndex)
{
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("Подтверждение удаления");
    msgBox.setText("Вы уверены, что хотите удалить эту фотографию?");
    msgBox.setIcon(QMessageBox::Question);
    msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    msgBox.setDefaultButton(QMessageBox::No);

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

    // Используем QAbstractButton* вместо QPushButton*
    QAbstractButton* yesButton = msgBox.button(QMessageBox::Yes);
    QAbstractButton* noButton = msgBox.button(QMessageBox::No);

    if (yesButton) {
        yesButton->setStyleSheet(
            "QPushButton {"
            "    background-color: #602F48;"
            "    color: white;"
            "    border: none;"
            "    border-radius: 6px;"
            "    padding: 8px 16px;"
            "    font-size: 14px;"
            "    font-weight: bold;"
            "    min-width: 80px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #502040;"
            "}"
            );
        yesButton->setText("Да");
    }

    if (noButton) {
        noButton->setStyleSheet(
            "QPushButton {"
            "    background-color: #602F48;"
            "    color: white;"
            "    border: none;"
            "    border-radius: 6px;"
            "    padding: 8px 16px;"
            "    font-size: 14px;"
            "    font-weight: bold;"
            "    min-width: 80px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #502040;"
            "}"
            );
        noButton->setText("Нет");
    }

    if (msgBox.exec() == QMessageBox::Yes) {
        if (DatabaseManager::instance().deleteDocumentPhoto(m_documentId, photoIndex)) {
            loadExistingPhotos();
        } else {
            QMessageBox errorBox(this);
            errorBox.setWindowTitle("Ошибка");
            errorBox.setText("Не удалось удалить фотографию");
            errorBox.setIcon(QMessageBox::Critical);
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
    }
}

void DocumentWidget::onDownloadClicked()
{
    downloadAllPhotos();
}

void DocumentWidget::onDeleteDocumentClicked()
{
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("Подтверждение удаления");
    msgBox.setText("Вы уверены, что хотите удалить этот документ?\nВсе прикрепленные фотографии также будут удалены.");
    msgBox.setIcon(QMessageBox::Question);
    msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    msgBox.setDefaultButton(QMessageBox::No);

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

    // Используем QAbstractButton* вместо QPushButton*
    QAbstractButton* yesButton = msgBox.button(QMessageBox::Yes);
    QAbstractButton* noButton = msgBox.button(QMessageBox::No);

    if (yesButton) {
        yesButton->setStyleSheet(
            "QPushButton {"
            "    background-color: #602F48;"
            "    color: white;"
            "    border: none;"
            "    border-radius: 6px;"
            "    padding: 8px 16px;"
            "    font-size: 14px;"
            "    font-weight: bold;"
            "    min-width: 80px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #502040;"
            "}"
            );
        yesButton->setText("Да");
    }

    if (noButton) {
        noButton->setStyleSheet(
            "QPushButton {"
            "    background-color: #602F48;"
            "    color: white;"
            "    border: none;"
            "    border-radius: 6px;"
            "    padding: 8px 16px;"
            "    font-size: 14px;"
            "    font-weight: bold;"
            "    min-width: 80px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #502040;"
            "}"
            );
        noButton->setText("Нет");
    }

    if (msgBox.exec() == QMessageBox::Yes) {
        if (DatabaseManager::instance().deleteDocument(m_documentId)) {
            emit documentDeleted(m_documentId);
            this->deleteLater();
        } else {
            QMessageBox errorBox(this);
            errorBox.setWindowTitle("Ошибка");
            errorBox.setText("Не удалось удалить документ");
            errorBox.setIcon(QMessageBox::Critical);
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
    }
}

void DocumentWidget::downloadAllPhotos()
{
    // Получаем все фотографии документа
    QVector<QVariantMap> photos = DatabaseManager::instance().getDocumentPhotos(m_documentId);

    if (photos.isEmpty()) {
        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Информация");
        msgBox.setText("В документе нет фотографий для скачивания");
        msgBox.setIcon(QMessageBox::Information);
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
        msgBox.exec();
        return;
    }

    // Предлагаем выбрать папку для сохранения
    QString dirPath = QFileDialog::getExistingDirectory(this,
        "Выберите папку для сохранения фотографий",
        QStandardPaths::writableLocation(QStandardPaths::DownloadLocation),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );

    if (dirPath.isEmpty()) {
        return;
    }

    // Создаем подпапку с названием документа
    QString documentName = m_nameLabel->text();
    // Заменяем недопустимые символы в названии
    QString safeDocumentName = documentName;
    safeDocumentName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");

    QString saveDirPath = dirPath + "/" + safeDocumentName;

    // Создаем папку
    QDir saveDir(saveDirPath);
    if (!saveDir.exists()) {
        if (!saveDir.mkpath(".")) {
            QMessageBox::warning(this, "Ошибка", "Не удалось создать папку для сохранения");
            return;
        }
    }

    // Сохраняем каждую фотографию
    int savedCount = 0;
    for (const QVariantMap& photo : photos) {
        int photoIndex = photo["photo_index"].toInt();
        QByteArray photoData = photo["photo_data"].toByteArray();

        if (!photoData.isEmpty()) {
            // Определяем формат файла по содержимому
            QString extension = ".jpg"; // по умолчанию
            if (photoData.startsWith("\x89PNG")) {
                extension = ".png";
            } else if (photoData.startsWith("GIF")) {
                extension = ".gif";
            } else if (photoData.startsWith("BM")) {
                extension = ".bmp";
            }

            QString photoFileName = saveDirPath + QString("/Фото_%1%2").arg(photoIndex).arg(extension);
            QFile photoFile(photoFileName);
            if (photoFile.open(QIODevice::WriteOnly)) {
                if (photoFile.write(photoData) != -1) {
                    savedCount++;
                }
                photoFile.close();
            }
        }
    }

    if (savedCount > 0) {
        QMessageBox::information(this, "Успех",
            QString("Успешно сохранено %1 фотографий в папку:\n%2").arg(savedCount).arg(saveDirPath));

        // Открываем папку в проводнике (опционально)
        #ifdef Q_OS_WIN
            QProcess::startDetached("explorer", {"/select,", QDir::toNativeSeparators(saveDirPath)});
        #elif defined(Q_OS_MAC)
            QProcess::startDetached("open", {saveDirPath});
        #elif defined(Q_OS_LINUX)
            QProcess::startDetached("xdg-open", {saveDirPath});
        #endif
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось сохранить ни одной фотографии");
    }
}

void DocumentWidget::updateDocumentName(const QString& newName)
{
    m_nameLabel->setText(newName);
    if (m_nameEdit->isVisible()) {
        m_nameEdit->setText(newName);
    }
}

void DocumentWidget::loadExistingPhotos()
{
    // Очищаем текущий список
    QLayoutItem* item;
    while ((item = m_photosLayout->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }

    // Загружаем фотографии из БД
    QVector<QVariantMap> photos = DatabaseManager::instance().getDocumentPhotos(m_documentId);

    for (const QVariantMap& photo : photos) {
        int photoIndex = photo["photo_index"].toInt();
        QString photoName = QString("Фото %1").arg(photoIndex);

        // Создаем виджет для каждой фотографии с рамкой
        QWidget *photoWidget = new QWidget();
        photoWidget->setFixedHeight(30);
        photoWidget->setStyleSheet(
            "QWidget {"
            "    background-color: #F8F9FA;"
            "    border: 1px solid #602F48;"
            "    border-radius: 6px;"
            "}"
            );

        QHBoxLayout *photoRowLayout = new QHBoxLayout(photoWidget);
        photoRowLayout->setContentsMargins(8, 4, 8, 4);
        photoRowLayout->setSpacing(6);

        QLabel *photoLabel = new QLabel(photoName);
        photoLabel->setStyleSheet(
            "QLabel {"
            "    font-size: 12px;"
            "    color: #602F48;"
            "    background: transparent;"
            "}"
            );
        photoLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        QPushButton *deleteButton = new QPushButton();
        deleteButton->setFixedSize(20, 20);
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

        connect(deleteButton, &QPushButton::clicked, [this, photoIndex]() {
            onDeletePhotoClicked(photoIndex);
        });

        photoRowLayout->addWidget(photoLabel, 1);
        photoRowLayout->addWidget(deleteButton);

        m_photosLayout->addWidget(photoWidget);
    }

    // Обновляем видимость кнопки добавления (максимум 4 фото)
    m_addPhotoButton->setVisible(photos.size() < 4);

    // РАСЧЕТ И УСТАНОВКА ФИКСИРОВАННОЙ ВЫСОТЫ
    int photoCount = photos.size();
    int baseHeight = 150; // Базовая высота без фото
    int photoSectionHeight = 35; // Высота секции с фото (30 + отступы)
    int buttonHeight = 35; // Высота кнопки добавления
    int deleteButtonHeight = 35; // Высота кнопки удаления документа

    int totalHeight = baseHeight + (photoCount * photoSectionHeight) + buttonHeight + deleteButtonHeight;
    totalHeight = qMin(totalHeight, 400); // Не больше 400px

    setFixedHeight(totalHeight);
}

void DocumentWidget::addPhoto(const QString& photoName, int photoId)
{
    // Этот метод может не понадобиться, так как мы перезагружаем все фото
    Q_UNUSED(photoName)
    Q_UNUSED(photoId)
}

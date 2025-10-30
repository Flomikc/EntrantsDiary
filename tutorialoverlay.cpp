#include "tutorialoverlay.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QApplication>
#include <QDebug>
#include <QResizeEvent>
#include <QTimer>

TutorialOverlay::TutorialOverlay(QStackedWidget *contentStack, QWidget *parent)
    : QWidget(parent), m_contentStack(contentStack), m_currentSlide(1), m_isActive(false)
{
    setupUI();
    setAttribute(Qt::WA_TransparentForMouseEvents, false);
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setFocusPolicy(Qt::StrongFocus);

    hide(); // Сразу скрываем
    m_nextButton->hide(); // Скрываем кнопки
    m_skipButton->hide();
}

void TutorialOverlay::setupUI()
{
    // Основной слайд
    m_slideLabel = new QLabel(this);
    m_slideLabel->setAlignment(Qt::AlignCenter);
    m_slideLabel->setStyleSheet("background: transparent; border: none;");
    m_slideLabel->setScaledContents(true);

    // Кнопка "Далее" (правый нижний угол)
    m_nextButton = new QPushButton(this);
    m_nextButton->setFixedSize(280, 40);
    m_nextButton->setStyleSheet(
        "QPushButton {"
        "    background-color: rgba(255, 255, 255, 0.0);"
        "    border-radius: 6px;"
        "    font-size: 12px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(255, 255, 255, 0.2);"
        "}"
        );
    m_nextButton->setText("");
    connect(m_nextButton, &QPushButton::clicked, this, &TutorialOverlay::nextSlide);

    // Кнопка "Пропустить" (под кнопкой "Далее")
    m_skipButton = new QPushButton(this);
    m_skipButton->setFixedSize(280, 40);
    m_skipButton->setStyleSheet(
        "QPushButton {"
        "    background-color: rgba(255, 255, 255, 0.0);"
        "    border-radius: 6px;"
        "    font-size: 12px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(255, 255, 255, 0.2);"
        "}"
        );
    m_skipButton->setText("");
    connect(m_skipButton, &QPushButton::clicked, this, &TutorialOverlay::skipTutorial);
}

void TutorialOverlay::startTutorial()
{
    m_currentSlide = 1;
    m_isActive = true;

    if (parentWidget()) {
        setGeometry(0, 0, 1200, 800);
        raise();
        show();
        setFocus();

        m_nextButton->show();
        m_skipButton->show();

        updateSlide();
    }
}

void TutorialOverlay::stopTutorial()
{
    m_isActive = false;
    hide();
    clearFocus();

    m_nextButton->hide();
    m_skipButton->hide();
}

void TutorialOverlay::nextSlide()
{
    if (m_currentSlide < 6) {
        m_currentSlide++;
        updateSlide();
    } else {
        // ПОСЛЕДНИЙ СЛАЙД - возвращаем на главную страницу
        switchToPage(0); // Переключаем на профиль (главную)
        stopTutorial();
    }
}

void TutorialOverlay::skipTutorial()
{
    // При пропуске возвращаем на главную страницу и показываем её интерфейс
    switchToPage(0); // Переключаем контент на профиль
    stopTutorial();
}

void TutorialOverlay::updateSlide()
{
    QString imagePath = QString(":/images/PAGE%1.png").arg(m_currentSlide);
    QPixmap pixmap(imagePath);

    if (!pixmap.isNull()) {
        // Устанавливаем точный размер 1200x800
        m_slideLabel->setPixmap(pixmap.scaled(1200, 800, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        m_slideLabel->setFixedSize(1200, 800); // Фиксируем размер
    } else {
        // Если изображение не загружается - покажем красный фон для теста
        m_slideLabel->setStyleSheet("background-color: red;");
        m_slideLabel->setText("Ошибка загрузки: " + imagePath);
    }

    // Переключаем страницы
    switch(m_currentSlide) {
    case 1: // Профиль
    case 3: // Профиль
        switchToPage(0);
        break;
    case 2: // AddPage
        switchToPage(1);
        break;
    case 4: // Документы
        switchToPage(2);
        break;
    case 5: // Помощь
        switchToPage(3);
        break;
    case 6: // Настройки
        switchToPage(4);
        break;
    }

    // Позиционирование кнопок
    int buttonX = width() - 120 - 160;
    int buttonY = height() - 107;
    m_nextButton->move(buttonX, buttonY);
    m_skipButton->move(buttonX, buttonY + 46);
}

void TutorialOverlay::switchToPage(int pageIndex)
{
    if (m_contentStack) {
        m_contentStack->setCurrentIndex(pageIndex);
    }
    emit changePageRequested(pageIndex);
}

void TutorialOverlay::keyPressEvent(QKeyEvent *event)
{
    if (!m_isActive) {
        QWidget::keyPressEvent(event);
        return;
    }

    switch (event->key()) {
    case Qt::Key_Enter:
    case Qt::Key_Return:
        nextSlide();
        break;
    case Qt::Key_Escape:
        skipTutorial();
        break;
    default:
        QWidget::keyPressEvent(event);
    }
}

void TutorialOverlay::mousePressEvent(QMouseEvent *event)
{
    // Пропускаем клики только по кнопкам, остальные игнорируем
    if (!childAt(event->pos())) {
        event->ignore();
        return;
    }
    QWidget::mousePressEvent(event);
}

void TutorialOverlay::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_isActive) {
        updateSlide();
    }
}

#ifndef TUTORIALOVERLAY_H
#define TUTORIALOVERLAY_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QKeyEvent>
#include <QStackedWidget>
#include <QTimer>

class TutorialOverlay : public QWidget
{
    Q_OBJECT

public:
    explicit TutorialOverlay(QStackedWidget *contentStack, QWidget *parent = nullptr);
    void startTutorial();
    void stopTutorial();

signals:
    void changePageRequested(int pageIndex);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void nextSlide();
    void skipTutorial();

private:
    void setupUI();
    void updateSlide();
    void switchToPage(int pageIndex);

    QLabel *m_slideLabel;
    QPushButton *m_nextButton;
    QPushButton *m_skipButton;
    QStackedWidget *m_contentStack;
    int m_currentSlide;
    bool m_isActive;
};

#endif // TUTORIALOVERLAY_H

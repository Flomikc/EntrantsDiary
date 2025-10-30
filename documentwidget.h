#ifndef DOCUMENTWIDGET_H
#define DOCUMENTWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QMessageBox>
#include <QFileDialog>
#include <databasemanager.h>

class DocumentWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DocumentWidget(int documentId, const QString& documentName, QWidget *parent = nullptr);
    void updateDocumentName(const QString& newName);
    void addPhoto(const QString& photoName, int photoId);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

signals:
    void documentNameChanged(int documentId, const QString& newName);
    void photoAdded(int documentId, const QString& photoPath);
    void photoDeleted(int photoId);
    void documentDeleted(int documentId); // ДОБАВИТЬ новый сигнал

private slots:
    void onEditName();
    void onFinishEditing();
    void onAddPhotoClicked();
    void onDeletePhotoClicked(int photoIndex);
    void onDownloadClicked();
    void onDeleteDocumentClicked(); // ДОБАВИТЬ новый слот

private:
    void setupUI();
    void loadExistingPhotos();
    void downloadAllPhotos(); // ДОБАВИТЬ метод для скачивания
    void downloadMultiplePhotos(const QVector<QVariantMap>& photos);

    int m_documentId;
    QLineEdit *m_nameEdit;
    QLabel *m_nameLabel;
    QPushButton *m_addPhotoButton;
    QPushButton *m_deleteDocumentButton; // ДОБАВИТЬ кнопку удаления
    QVBoxLayout *m_photosLayout;
    QWidget *m_photosContainer;
};

#endif // DOCUMENTWIDGET_H

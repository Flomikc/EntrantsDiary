#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QVariantMap>
#include <QVector>

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    static DatabaseManager& instance();
    bool initializeDatabase();
    bool deleteDocument(int documentId);
    bool updateUsername(int userId, const QString& newUsername);
    bool updatePassword(int userId, const QString& newPassword);

    // Методы для работы с документами (новая структура с 4 полями BLOB)
    bool createDocumentTable();
    bool addDocumentPhoto(int documentId, const QByteArray& photoData, const QString& photoName = "");
    bool deleteDocumentPhoto(int documentId, int photoIndex);
    QVector<QVariantMap> getDocumentPhotos(int documentId);
    bool updateDocumentName(int documentId, const QString& newName);
    int getAvailablePhotoSlot(int documentId);

    // Методы для работы с пользователями
    bool createUser(const QString& username, const QString& password, int avatarId = 1);
    bool authenticateUser(const QString& username, const QString& password);
    int getUserId(const QString& username);
    bool userExists(const QString& username);

    // Методы для работы с постами
    int createPost(int profileId, const QString& organization, const QString& address,
                   int statusId, int formOfStudyId, int documentTypeId, const QString& phone,
                   const QString& placeToOriginal, const QString& placeToCopy,
                   int paidSeats, int budgetSeats, const QString& speciality);
    QVector<QVariantMap> getUserPosts(int profileId);
    bool updatePost(int postId, const QString& organization, const QString& address,
                    int statusId, int formOfStudyId, int documentTypeId, const QString& phone,
                    const QString& placeToOriginal, const QString& placeToCopy,
                    int paidSeats, int budgetSeats, const QString& speciality);
    bool deletePost(int postId);
    bool updateUserAvatar(int userId, const QByteArray& avatarData);
    QByteArray getUserAvatar(int userId);

    // Методы для работы с документами
    int createDocument(int profileId, const QString& documentName);
    QVector<QVariantMap> getUserDocuments(int profileId);

    // Методы для статистики
    QVariantMap getUserStatistics(int profileId);

    // Методы для справочных данных
    QVector<QVariantMap> getStatuses();
    QVector<QVariantMap> getFormOfStudies();
    QVector<QVariantMap> getDocumentTypes();

private:
    DatabaseManager() = default;
    ~DatabaseManager();
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    QSqlDatabase m_database;
    bool createTables();
    bool insertDefaultData();
    QString hashPassword(const QString& password);
};

#endif // DATABASEMANAGER_H

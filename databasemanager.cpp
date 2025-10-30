#include "databasemanager.h"
#include <QCryptographicHash>
#include <QCoreApplication>

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::~DatabaseManager()
{
    if (m_database.isOpen()) {
        m_database.close();
    }
}



bool DatabaseManager::updateUserAvatar(int userId, const QByteArray& avatarData)
{
    qDebug() << "=== updateUserAvatar DEBUG ===";
    qDebug() << "User ID:" << userId;
    qDebug() << "Avatar data size:" << avatarData.size();

    QSqlQuery query;

    // Сначала проверяем, есть ли уже аватар у пользователя
    query.prepare("SELECT avatar_id FROM Profiles WHERE profiles_id = ?");
    query.addBindValue(userId);

    int currentAvatarId = 1; // По умолчанию

    if (query.exec() && query.next()) {
        currentAvatarId = query.value(0).toInt();
        qDebug() << "Current avatar ID:" << currentAvatarId;
    } else {
        qDebug() << "Error getting current avatar:" << query.lastError().text();
    }

    // Если у пользователя стандартный аватар (ID=1), создаем новый
    if (currentAvatarId == 1) {
        qDebug() << "Creating new avatar record";

        // Находим максимальный avatar_id и создаем новый
        query.exec("SELECT MAX(avatar_id) FROM Avatar");
        int newAvatarId = 2; // По умолчанию
        if (query.next()) {
            newAvatarId = query.value(0).toInt() + 1;
        }
        qDebug() << "New avatar ID:" << newAvatarId;

        // ВАЖНО: Проверяем структуру таблицы Avatar
        // Сначала попробуем с picture
        query.prepare("INSERT INTO Avatar (avatar_id, nameofavatar, picture) VALUES (?, 'UserAvatar', ?)");
        query.addBindValue(newAvatarId);
        query.addBindValue(avatarData);

        if (!query.exec()) {
            qDebug() << "Insert with picture failed:" << query.lastError().text();

            // Если не получилось, пробуем без picture (только обязательные поля)
            query.prepare("INSERT INTO Avatar (avatar_id, nameofavatar) VALUES (?, 'UserAvatar')");
            query.addBindValue(newAvatarId);

            if (!query.exec()) {
                qDebug() << "Insert without picture also failed:" << query.lastError().text();
                return false;
            }

            qDebug() << "Insert without picture succeeded";
        } else {
            qDebug() << "Insert with picture succeeded";
        }

        // Обновляем профиль пользователя
        query.prepare("UPDATE Profiles SET avatar_id = ? WHERE profiles_id = ?");
        query.addBindValue(newAvatarId);
        query.addBindValue(userId);

        if (!query.exec()) {
            qDebug() << "Update profile error:" << query.lastError().text();
            return false;
        }

    } else {
        // Обновляем существующую аватарку
        qDebug() << "Updating existing avatar ID:" << currentAvatarId;

        // Пробуем обновить picture
        query.prepare("UPDATE Avatar SET picture = ? WHERE avatar_id = ?");
        query.addBindValue(avatarData);
        query.addBindValue(currentAvatarId);

        if (!query.exec()) {
            qDebug() << "Update picture failed:" << query.lastError().text();

            // Если поле picture не существует, добавляем его
            query.exec("PRAGMA table_info(Avatar)");
            bool hasPictureField = false;
            while (query.next()) {
                if (query.value(1).toString() == "picture") {
                    hasPictureField = true;
                    break;
                }
            }

            if (!hasPictureField) {
                qDebug() << "Adding picture field to Avatar table";
                if (query.exec("ALTER TABLE Avatar ADD COLUMN picture BLOB")) {
                    qDebug() << "Successfully added picture column";
                    // Повторяем попытку обновления
                    query.prepare("UPDATE Avatar SET picture = ? WHERE avatar_id = ?");
                    query.addBindValue(avatarData);
                    query.addBindValue(currentAvatarId);
                    if (!query.exec()) {
                        qDebug() << "Still failed after adding column:" << query.lastError().text();
                        return false;
                    }
                } else {
                    qDebug() << "Failed to add picture column:" << query.lastError().text();
                    return false;
                }
            }
        } else {
            qDebug() << "Update picture succeeded";
        }
    }

    qDebug() << "Avatar update completed successfully";
    return true;
}

bool DatabaseManager::deleteDocument(int documentId)
{
    QSqlQuery query;
    query.prepare("DELETE FROM DocumentLibrary WHERE documentlibrary_id = ?");
    query.addBindValue(documentId);

    bool success = query.exec();
    if (!success) {
        qDebug() << "Delete document error:" << query.lastError();
    }
    return success;
}

QByteArray DatabaseManager::getUserAvatar(int userId)
{
    QSqlQuery query;
    query.prepare("SELECT a.picture FROM Avatar a "
                  "JOIN Profiles p ON p.avatar_id = a.avatar_id "
                  "WHERE p.profiles_id = ? AND a.picture IS NOT NULL");
    query.addBindValue(userId);

    if (query.exec() && query.next()) {
        QByteArray avatarData = query.value(0).toByteArray();
        qDebug() << "Avatar data size from DB:" << avatarData.size();
        return avatarData;
    }

    qDebug() << "No avatar found in DB for user:" << userId;
    return QByteArray();
}

bool DatabaseManager::initializeDatabase()
{
    m_database = QSqlDatabase::addDatabase("QSQLITE");

    // Получаем путь к папке с исполняемым файлом
    QString appDir = QCoreApplication::applicationDirPath();
    QString dbPath = appDir + "/entrants_diary.db";

    m_database.setDatabaseName(dbPath);

    qDebug() << "Database path:" << dbPath;

    if (!m_database.open()) {
        qDebug() << "Error: connection with database failed -" << m_database.lastError().text();
        return false;
    }

    qDebug() << "Database: connection ok";
    return createTables() && insertDefaultData();
}

bool DatabaseManager::updateUsername(int userId, const QString& newUsername)
{
    // Проверяем, не занято ли имя другим пользователем
    QSqlQuery checkQuery;
    checkQuery.prepare("SELECT profiles_id FROM Profiles WHERE username = ? AND profiles_id != ?");
    checkQuery.addBindValue(newUsername);
    checkQuery.addBindValue(userId);

    if (checkQuery.exec() && checkQuery.next()) {
        return false; // Имя уже занято другим пользователем
    }

    QSqlQuery query;
    query.prepare("UPDATE Profiles SET username = ? WHERE profiles_id = ?");
    query.addBindValue(newUsername);
    query.addBindValue(userId);
    return query.exec();
}

bool DatabaseManager::updatePassword(int userId, const QString& newPassword)
{
    QSqlQuery query;
    query.prepare("UPDATE Profiles SET hash_password = ? WHERE profiles_id = ?");
    query.addBindValue(hashPassword(newPassword));
    query.addBindValue(userId);
    return query.exec();
}

bool DatabaseManager::createTables()
{
    QSqlQuery query;

    // Таблица Avatar
    bool success = query.exec("CREATE TABLE IF NOT EXISTS Avatar ("
                              "avatar_id INTEGER PRIMARY KEY,"
                              "nameofavatar TEXT,"
                              "picture BLOB)");
    if (!success) qDebug() << "Create Avatar error:" << query.lastError();

    // Таблица Profiles
    success = query.exec("CREATE TABLE IF NOT EXISTS Profiles ("
                         "profiles_id INTEGER PRIMARY KEY AUTOINCREMENT,"
                         "username TEXT UNIQUE,"
                         "avatar_id INTEGER DEFAULT 1,"
                         "hash_password TEXT,"
                         "FOREIGN KEY (avatar_id) REFERENCES Avatar(avatar_id))");
    if (!success) qDebug() << "Create Profiles error:" << query.lastError();

    // Таблица DocumentLibrary (НОВАЯ СТРУКТУРА)
    success = createDocumentTable();

    // Остальные таблицы...
    success = query.exec("CREATE TABLE IF NOT EXISTS Status ("
                         "status_id INTEGER PRIMARY KEY,"
                         "nameofstatus TEXT)");
    if (!success) qDebug() << "Create Status error:" << query.lastError();

    success = query.exec("CREATE TABLE IF NOT EXISTS Formofstudy ("
                         "formofstudy_id INTEGER PRIMARY KEY,"
                         "nameofform TEXT)");
    if (!success) qDebug() << "Create Formofstudy error:" << query.lastError();

    success = query.exec("CREATE TABLE IF NOT EXISTS Typeofdocuments ("
                         "typeofdocuments_id INTEGER PRIMARY KEY,"
                         "nameoftype TEXT)");
    if (!success) qDebug() << "Create Typeofdocuments error:" << query.lastError();

    success = query.exec("CREATE TABLE IF NOT EXISTS Posts ("
                         "posts_id INTEGER PRIMARY KEY AUTOINCREMENT,"
                         "profiles_id INTEGER,"
                         "nameoforganization TEXT,"
                         "addressoforg TEXT,"
                         "status_id INTEGER,"
                         "formofstudy_id INTEGER,"
                         "typeofdocuments_id INTEGER,"
                         "phone TEXT,"
                         "placetooriginal TEXT,"
                         "placetocopy TEXT,"
                         "numberofseatspaid INTEGER,"
                         "numberofseatsbudget INTEGER,"
                         "Speciality TEXT,"
                         "FOREIGN KEY (profiles_id) REFERENCES Profiles(profiles_id),"
                         "FOREIGN KEY (status_id) REFERENCES Status(status_id),"
                         "FOREIGN KEY (formofstudy_id) REFERENCES Formofstudy(formofstudy_id),"
                         "FOREIGN KEY (typeofdocuments_id) REFERENCES Typeofdocuments(typeofdocuments_id))");
    if (!success) qDebug() << "Create Posts error:" << query.lastError();

    return true;
}

bool DatabaseManager::insertDefaultData()
{
    QSqlQuery query;

    // Добавляем стандартный аватар
    query.exec("INSERT OR IGNORE INTO Avatar (avatar_id, nameofavatar) VALUES (1, 'Default')");

    // Добавляем стандартные статусы
    query.exec("INSERT OR IGNORE INTO Status (status_id, nameofstatus) VALUES "
               "(1, 'Подано'), (2, 'В статусе ожидания'), (3, 'Принято'), (4, 'Отклонено')");

    // Добавляем формы обучения
    query.exec("INSERT OR IGNORE INTO Formofstudy (formofstudy_id, nameofform) VALUES "
               "(1, 'Очная'), (2, 'Заочная'), (3, 'Очно-Заочная')");

    // Добавляем типы документов
    query.exec("INSERT OR IGNORE INTO Typeofdocuments (typeofdocuments_id, nameoftype) VALUES "
               "(1, 'Оригиналы'), (2, 'Копии')");

    return true;
}

QString DatabaseManager::hashPassword(const QString& password)
{
    return QString(QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256).toHex());
}

bool DatabaseManager::createUser(const QString& username, const QString& password, int avatarId)
{
    QSqlQuery query;
    query.prepare("INSERT INTO Profiles (username, avatar_id, hash_password) VALUES (?, ?, ?)");
    query.addBindValue(username);
    query.addBindValue(avatarId);
    query.addBindValue(hashPassword(password));

    return query.exec();
}

bool DatabaseManager::authenticateUser(const QString& username, const QString& password)
{
    QSqlQuery query;
    query.prepare("SELECT hash_password FROM Profiles WHERE username = ?");
    query.addBindValue(username);

    if (query.exec() && query.next()) {
        QString storedHash = query.value(0).toString();
        return storedHash == hashPassword(password);
    }

    return false;
}

int DatabaseManager::getUserId(const QString& username)
{
    QSqlQuery query;
    query.prepare("SELECT profiles_id FROM Profiles WHERE username = ?");
    query.addBindValue(username);

    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }

    return -1;
}

bool DatabaseManager::userExists(const QString& username)
{
    QSqlQuery query;
    query.prepare("SELECT 1 FROM Profiles WHERE username = ?");
    query.addBindValue(username);

    return query.exec() && query.next();
}

int DatabaseManager::createPost(int profileId, const QString& organization, const QString& address,
                                int statusId, int formOfStudyId, int documentTypeId, const QString& phone,
                                const QString& placeToOriginal, const QString& placeToCopy,
                                int paidSeats, int budgetSeats, const QString& speciality)
{
    QSqlQuery query;
    query.prepare("INSERT INTO Posts (profiles_id, nameoforganization, addressoforg, status_id, "
                  "formofstudy_id, typeofdocuments_id, phone, placetooriginal, placetocopy, "
                  "numberofseatspaid, numberofseatsbudget, Speciality) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");

    query.addBindValue(profileId);
    query.addBindValue(organization);
    query.addBindValue(address);
    query.addBindValue(statusId);
    query.addBindValue(formOfStudyId);
    query.addBindValue(documentTypeId);
    query.addBindValue(phone);
    query.addBindValue(placeToOriginal);
    query.addBindValue(placeToCopy);
    query.addBindValue(paidSeats);
    query.addBindValue(budgetSeats);
    query.addBindValue(speciality);

    if (query.exec()) {
        return query.lastInsertId().toInt();
    } else {
        qDebug() << "Create post error:" << query.lastError();
        return -1;
    }
}

QVector<QVariantMap> DatabaseManager::getUserPosts(int profileId)
{
    QVector<QVariantMap> posts;

    QSqlQuery query;
    query.prepare("SELECT p.*, s.nameofstatus, f.nameofform, t.nameoftype "
                  "FROM Posts p "
                  "LEFT JOIN Status s ON p.status_id = s.status_id "
                  "LEFT JOIN Formofstudy f ON p.formofstudy_id = f.formofstudy_id "
                  "LEFT JOIN Typeofdocuments t ON p.typeofdocuments_id = t.typeofdocuments_id "
                  "WHERE p.profiles_id = ? "
                  "ORDER BY p.posts_id DESC");
    query.addBindValue(profileId);

    if (query.exec()) {
        while (query.next()) {
            QVariantMap post;
            post["posts_id"] = query.value("posts_id");
            post["nameoforganization"] = query.value("nameoforganization");
            post["Speciality"] = query.value("Speciality");
            post["addressoforg"] = query.value("addressoforg");
            post["phone"] = query.value("phone");
            post["numberofseatsbudget"] = query.value("numberofseatsbudget");
            post["numberofseatspaid"] = query.value("numberofseatspaid");
            post["placetooriginal"] = query.value("placetooriginal");
            post["placetocopy"] = query.value("placetocopy");
            post["nameofstatus"] = query.value("nameofstatus");
            post["nameofform"] = query.value("nameofform");
            post["nameoftype"] = query.value("nameoftype");

            posts.append(post);
        }
    } else {
        qDebug() << "Get user posts error:" << query.lastError();
    }

    return posts;
}

QVector<QVariantMap> DatabaseManager::getUserDocuments(int profileId)
{
    QVector<QVariantMap> documents;

    QSqlQuery query;
    query.prepare("SELECT documentlibrary_id, nameofdocument FROM DocumentLibrary WHERE profiles_id = ?");
    query.addBindValue(profileId);

    if (query.exec()) {
        while (query.next()) {
            QVariantMap document;
            document["documentlibrary_id"] = query.value("documentlibrary_id");
            document["nameofdocument"] = query.value("nameofdocument");
            documents.append(document);
        }
    }

    return documents;
}

QVariantMap DatabaseManager::getUserStatistics(int profileId)
{
    QVariantMap stats;

    QSqlQuery query;

    // Общее количество заявок
    query.prepare("SELECT COUNT(*) as total FROM Posts WHERE profiles_id = ?");
    query.addBindValue(profileId);
    if (query.exec() && query.next()) {
        stats["totalPosts"] = query.value("total");
    }

    // Сумма бюджетных мест
    query.prepare("SELECT COALESCE(SUM(numberofseatsbudget), 0) as total_budget FROM Posts WHERE profiles_id = ?");
    query.addBindValue(profileId);
    if (query.exec() && query.next()) {
        stats["totalBudgetSeats"] = query.value("total_budget");
    }

    // Сумма платных мест
    query.prepare("SELECT COALESCE(SUM(numberofseatspaid), 0) as total_paid FROM Posts WHERE profiles_id = ?");
    query.addBindValue(profileId);
    if (query.exec() && query.next()) {
        stats["totalPaidSeats"] = query.value("total_paid");
    }

    return stats;
}

int DatabaseManager::createDocument(int profileId, const QString& documentName)
{
    QSqlQuery query;
    query.prepare("INSERT INTO DocumentLibrary (profiles_id, nameofdocument) VALUES (?, ?)");
    query.addBindValue(profileId);
    query.addBindValue(documentName);

    if (query.exec()) {
        return query.lastInsertId().toInt();
    }

    return -1;
}

bool DatabaseManager::deletePost(int postId)
{
    QSqlQuery query;
    query.prepare("DELETE FROM Posts WHERE posts_id = ?");
    query.addBindValue(postId);

    return query.exec();
}
bool DatabaseManager::updatePost(int postId, const QString& organization, const QString& address,
                                 int statusId, int formOfStudyId, int documentTypeId, const QString& phone,
                                 const QString& placeToOriginal, const QString& placeToCopy,
                                 int paidSeats, int budgetSeats, const QString& speciality)
{
    QSqlQuery query;
    query.prepare("UPDATE Posts SET "
                  "nameoforganization = ?, "
                  "addressoforg = ?, "
                  "status_id = ?, "
                  "formofstudy_id = ?, "
                  "typeofdocuments_id = ?, "
                  "phone = ?, "
                  "placetooriginal = ?, "
                  "placetocopy = ?, "
                  "numberofseatspaid = ?, "
                  "numberofseatsbudget = ?, "
                  "Speciality = ? "
                  "WHERE posts_id = ?");

    query.addBindValue(organization);
    query.addBindValue(address);
    query.addBindValue(statusId);
    query.addBindValue(formOfStudyId);
    query.addBindValue(documentTypeId);
    query.addBindValue(phone);
    query.addBindValue(placeToOriginal);
    query.addBindValue(placeToCopy);
    query.addBindValue(paidSeats);
    query.addBindValue(budgetSeats);
    query.addBindValue(speciality);
    query.addBindValue(postId);

    return query.exec();
}

// === НОВЫЕ МЕТОДЫ ДЛЯ ДОКУМЕНТОВ ===

bool DatabaseManager::createDocumentTable()
{
    QSqlQuery query;
    bool success = query.exec("CREATE TABLE IF NOT EXISTS DocumentLibrary ("
                              "documentlibrary_id INTEGER PRIMARY KEY AUTOINCREMENT,"
                              "profiles_id INTEGER,"
                              "nameofdocument TEXT,"
                              "photo1 BLOB,"
                              "photo2 BLOB,"
                              "photo3 BLOB,"
                              "photo4 BLOB)");
    if (!success) qDebug() << "Create DocumentLibrary error:" << query.lastError();
    return success;
}

bool DatabaseManager::addDocumentPhoto(int documentId, const QByteArray& photoData, const QString& photoName)
{
    qDebug() << "=== addDocumentPhoto DEBUG ===";
    qDebug() << "Document ID:" << documentId;
    qDebug() << "Photo data size:" << photoData.size();
    qDebug() << "Photo name:" << photoName;

    // Находим первый свободный слот для фото
    int availableSlot = getAvailablePhotoSlot(documentId);
    qDebug() << "Available slot:" << availableSlot;

    if (availableSlot == -1) {
        qDebug() << "All slots are occupied";
        return false; // Все слоты заняты
    }

    // Обновляем соответствующий слот
    QSqlQuery query;
    QString sql = QString("UPDATE DocumentLibrary SET photo%1 = ? WHERE documentlibrary_id = ?").arg(availableSlot);
    qDebug() << "SQL:" << sql;

    query.prepare(sql);
    query.addBindValue(photoData);
    query.addBindValue(documentId);

    bool success = query.exec();
    qDebug() << "Query executed:" << success;

    if (!success) {
        qDebug() << "SQL Error:" << query.lastError().text();
        qDebug() << "SQL Error details:" << query.lastError().databaseText();
    }

    qDebug() << "=== END DEBUG ===";
    return success;
}

bool DatabaseManager::deleteDocumentPhoto(int documentId, int photoIndex)
{
    if (photoIndex < 1 || photoIndex > 4) return false;

    QSqlQuery query;
    query.prepare(QString("UPDATE DocumentLibrary SET photo%1 = NULL WHERE documentlibrary_id = ?").arg(photoIndex));
    query.addBindValue(documentId);
    return query.exec();
}

bool DatabaseManager::updateDocumentName(int documentId, const QString& newName)
{
    QSqlQuery query;
    query.prepare("UPDATE DocumentLibrary SET nameofdocument = ? WHERE documentlibrary_id = ?");
    query.addBindValue(newName);
    query.addBindValue(documentId);

    bool success = query.exec();
    if (!success) {
        qDebug() << "Update document name error:" << query.lastError();
    }
    return success;
}

QVector<QVariantMap> DatabaseManager::getDocumentPhotos(int documentId)
{
    QVector<QVariantMap> photos;

    QSqlQuery query;
    query.prepare("SELECT photo1, photo2, photo3, photo4 FROM DocumentLibrary WHERE documentlibrary_id = ?");
    query.addBindValue(documentId);

    if (query.exec() && query.next()) {
        for (int i = 1; i <= 4; i++) {
            QByteArray photoData = query.value(i-1).toByteArray();
            if (!photoData.isEmpty()) {
                QVariantMap photo;
                photo["photo_index"] = i;
                photo["photo_data"] = photoData;
                photo["photo_name"] = QString("Фото %1").arg(i);
                photos.append(photo);
            }
        }
    }

    return photos;
}

int DatabaseManager::getAvailablePhotoSlot(int documentId)
{
    QSqlQuery query;
    query.prepare("SELECT photo1, photo2, photo3, photo4 FROM DocumentLibrary WHERE documentlibrary_id = ?");
    query.addBindValue(documentId);

    qDebug() << "=== getAvailablePhotoSlot DEBUG ===";
    qDebug() << "Checking document:" << documentId;

    if (query.exec() && query.next()) {
        qDebug() << "Query executed successfully";
        for (int i = 1; i <= 4; i++) {
            QVariant value = query.value(i-1);
            qDebug() << "Slot" << i << "value isNull:" << value.isNull() << "isEmpty:" << value.toByteArray().isEmpty();
            if (value.isNull() || value.toByteArray().isEmpty()) {
                qDebug() << "Found available slot:" << i;
                return i;
            }
        }
    } else {
        qDebug() << "Query failed:" << query.lastError().text();
    }
    qDebug() << "No available slots found";
    return -1; // Все слоты заняты
}

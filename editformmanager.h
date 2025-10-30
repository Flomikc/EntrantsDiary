#ifndef EDITFORMMANAGER_H
#define EDITFORMMANAGER_H

#include <QObject>
#include <QVariantMap>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QMessageBox>
#include "databasemanager.h"

class EditFormManager : public QObject
{
    Q_OBJECT

public:
    explicit EditFormManager(QObject *parent = nullptr);

    // Метод для заполнения формы данными записи
    void populateFormWithData(const QVariantMap& postData,
                             QLineEdit* nameInput,
                             QLineEdit* specialtyInput,
                             QLineEdit* addressInput,
                             QLineEdit* phoneInput,
                             QLineEdit* budgetInput,
                             QLineEdit* paidInput,
                             QLineEdit* originalsInput,
                             QLineEdit* copiesInput,
                             QComboBox* educationFormComboBox,
                             QComboBox* statusComboBox,
                             QCheckBox* originalsCheckbox);

    // Метод для обновления записи в БД
    bool updatePost(int postId, int userId,
                   const QString& organization,
                   const QString& speciality,
                   const QString& address,
                   const QString& phone,
                   int budgetSeats,
                   int paidSeats,
                   const QString& placeOriginal,
                   const QString& placeCopy,
                   int formOfStudyId,
                   int statusId,
                   int documentTypeId);

private:
    int convertFormOfStudyToId(const QString& formName);
    int convertStatusToId(const QString& statusName);
    int convertDocumentTypeToId(const QString& typeName);
};

#endif // EDITFORMMANAGER_H

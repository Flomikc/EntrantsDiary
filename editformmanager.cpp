#include "editformmanager.h"

EditFormManager::EditFormManager(QObject *parent) : QObject(parent)
{
}

void EditFormManager::populateFormWithData(const QVariantMap& postData,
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
                                          QCheckBox* originalsCheckbox)
{
    // Заполняем текстовые поля
    nameInput->setText(postData["nameoforganization"].toString());
    specialtyInput->setText(postData["Speciality"].toString());
    addressInput->setText(postData["addressoforg"].toString());
    phoneInput->setText(postData["phone"].toString());
    budgetInput->setText(postData["numberofseatsbudget"].toString());
    paidInput->setText(postData["numberofseatspaid"].toString());
    originalsInput->setText(postData["placetooriginal"].toString());
    copiesInput->setText(postData["placetocopy"].toString());

    // Устанавливаем комбобоксы
    QString formName = postData["nameofform"].toString();
    if (formName == "Очная") educationFormComboBox->setCurrentIndex(0);
    else if (formName == "Заочная") educationFormComboBox->setCurrentIndex(1);
    else if (formName == "Очно-Заочная") educationFormComboBox->setCurrentIndex(2);

    QString statusName = postData["nameofstatus"].toString();
    if (statusName == "Подано") statusComboBox->setCurrentIndex(0);
    else if (statusName == "В статусе ожидания") statusComboBox->setCurrentIndex(1);
    else if (statusName == "Принято") statusComboBox->setCurrentIndex(2);
    else if (statusName == "Отклоненно") statusComboBox->setCurrentIndex(3);

    // Устанавливаем чекбокс
    QString documentType = postData["nameoftype"].toString();
    originalsCheckbox->setChecked(documentType == "Оригиналы");
}

bool EditFormManager::updatePost(int postId, int userId,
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
                                 int documentTypeId)
{
    QSqlQuery query;
    query.prepare("UPDATE Posts SET "
                  "nameoforganization = ?, "
                  "Speciality = ?, "
                  "addressoforg = ?, "
                  "phone = ?, "
                  "numberofseatsbudget = ?, "
                  "numberofseatspaid = ?, "
                  "placetooriginal = ?, "
                  "placetocopy = ?, "
                  "formofstudy_id = ?, "
                  "status_id = ?, "
                  "typeofdocuments_id = ? "
                  "WHERE posts_id = ?");

    query.addBindValue(organization);
    query.addBindValue(speciality);
    query.addBindValue(address);
    query.addBindValue(phone);
    query.addBindValue(budgetSeats);
    query.addBindValue(paidSeats);
    query.addBindValue(placeOriginal);
    query.addBindValue(placeCopy);
    query.addBindValue(formOfStudyId);
    query.addBindValue(statusId);
    query.addBindValue(documentTypeId);
    query.addBindValue(postId);

    bool success = query.exec();

    if (!success) {
        qDebug() << "Update post error:" << query.lastError();
    } else {
        qDebug() << "Successfully updated post ID:" << postId;
    }

    return success;
}

int EditFormManager::convertFormOfStudyToId(const QString& formName)
{
    if (formName == "Очная") return 1;
    if (formName == "Заочная") return 2;
    if (formName == "Очно-Заочная") return 3;
    return 1; // По умолчанию
}

int EditFormManager::convertStatusToId(const QString& statusName)
{
    if (statusName == "Подано") return 1;
    if (statusName == "В статусе ожидания") return 2;
    if (statusName == "Принято") return 3;
    if (statusName == "Отклоненно") return 4;
    return 1; // По умолчанию
}

int EditFormManager::convertDocumentTypeToId(const QString& typeName)
{
    return (typeName == "Оригиналы") ? 1 : 2;
}

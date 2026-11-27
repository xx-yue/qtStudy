#pragma once

#include <QDialog>

#include "models/ScoreRecord.h"

class QDateEdit;
class QLineEdit;
class QLabel;

/**
 * @brief 录入/修改成绩对话框（界面层）
 */
class ScoreEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ScoreEditDialog(const ScoreRecord &record, QWidget *parent = nullptr);

    bool hasValue() const { return m_hasValue; }
    double value() const { return m_value; }
    QDate examDate() const { return m_date; }

private slots:
    void onAccepted();

private:
    ScoreRecord m_record;
    bool m_hasValue = false;
    double m_value = 0;
    QDate m_date;

    QLineEdit *m_valueEdit;
    QDateEdit *m_dateEdit;
};

#ifndef PLANNINGCENTERDIALOG_H
#define PLANNINGCENTERDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QLabel>
#include <QProgressBar>
#include <QTextEdit>
#include "planningcenterclient.h"

class PlanningCenterDialog : public QDialog {
    Q_OBJECT

public:
    explicit PlanningCenterDialog(QWidget *parent = nullptr);
    ~PlanningCenterDialog() override = default;

private slots:
    void onTestConnection();
    void onStartImport();
    void onSaveCredentials();
    void onClearCredentials();

private:
    void setupUI();
    void loadCredentials();
    // Busy state for the import button: "Importing…" + disabled while the
    // pipeline runs, restored to the idle label afterwards. The import is
    // asynchronous (one HTTP round-trip per scope), so the state is toggled
    // explicitly rather than scoped to a stack frame.
    void setImportBusy(bool busy);

    PlanningCenterClient m_client;

    QLineEdit* m_txtAppId;
    QLineEdit* m_txtSecret;
    QPushButton* m_btnTest;
    QPushButton* m_btnSaveCreds;
    QPushButton* m_btnClearCreds;
    QLabel* m_lblStatus;

    QCheckBox* m_chkImportPeople;
    QCheckBox* m_chkImportGroups;
    QCheckBox* m_chkImportServices;
    QCheckBox* m_chkImportGiving;

    QPushButton* m_btnImport;
    QProgressBar* m_progressBar;
    QTextEdit* m_txtLog;
    // The import button's original label, kept so the busy state can put it
    // back exactly as it was when the import finishes.
    QString m_importButtonText;
};

#endif // PLANNINGCENTERDIALOG_H

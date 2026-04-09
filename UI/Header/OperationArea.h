#ifndef WINGUIDER_OPERATIONAREA_H
#define WINGUIDER_OPERATIONAREA_H

#include <QWidget>

class QLabel;
class QPushButton;
class QPlainTextEdit;

class OperationArea : public QWidget {
    Q_OBJECT

public:
    explicit OperationArea(QWidget *parent = nullptr);
    void setCommandScript(const QString &script);
    void runLoadedCommands();

signals:
    void commandStarted(const QString &commandText);
    void commandFinished(const QString &resultText, bool success);

private slots:
    void executeCommands();

private:
    void insertTemplate(const QString &templateText);
    void updateStatus(const QString &text, bool success);

    QPlainTextEdit *m_commandEditor = nullptr;
    QPlainTextEdit *m_logViewer = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_executeButton = nullptr;
};

#endif // WINGUIDER_OPERATIONAREA_H

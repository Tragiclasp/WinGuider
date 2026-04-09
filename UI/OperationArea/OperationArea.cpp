#include "OperationArea.h"

#include <QFutureWatcher>
#include <QGridLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextCursor>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrent>

#include "WinOperation.h"

namespace {
    struct CommandResult {
        bool success = false;
        QString summary;
    };

    struct ParsedCommandLine {
        bool valid = false;
        QString displayLine;
        QString commandName;
        QString argumentText;
    };

    ParsedCommandLine parseCommandLine(const QString &rawLine) {
        ParsedCommandLine parsed;
        parsed.displayLine = rawLine.trimmed();
        if (parsed.displayLine.isEmpty()) {
            return parsed;
        }

        const int separatorIndex = parsed.displayLine.indexOf(QRegularExpression(QStringLiteral("\\s")));
        if (separatorIndex < 0) {
            parsed.commandName = parsed.displayLine.toLower();
        } else {
            parsed.commandName = parsed.displayLine.left(separatorIndex).trimmed().toLower();
            parsed.argumentText = parsed.displayLine.mid(separatorIndex + 1).trimmed();
        }

        parsed.valid = !parsed.commandName.isEmpty();
        return parsed;
    }

    void releaseState(WinGuider::Core::WinOperation::BasicCmdArg &state) {
        if (state.pContainer != nullptr) {
            state.pContainer->Release();
            state.pContainer = nullptr;
        }
        if (state.pWindow != nullptr) {
            state.pWindow->Release();
            state.pWindow = nullptr;
        }
        if (state.pAutomation != nullptr) {
            state.pAutomation->Release();
            state.pAutomation = nullptr;
        }
        CoUninitialize();
    }

    CommandResult runCommandScript(const QString &script) {
        using namespace WinGuider::Core::WinOperation;

        QStringList logs;
        BasicCmdArg state{nullptr, nullptr, nullptr};
        bool success = true;

        const QStringList commands = script.split(QRegularExpression(QStringLiteral("[\r\n]+")), Qt::KeepEmptyParts);
        const QSet<QString> supportedCommands = {
            QStringLiteral("opensettings"),
            QStringLiteral("setcontainer"),
            QStringLiteral("clickcontainer"),
            QStringLiteral("settogglestate"),
            QStringLiteral("setexpcolstate"),
            QStringLiteral("setrangevalue"),
            QStringLiteral("opencontrol")
        };

        for (const QString &rawLine : commands) {
            const ParsedCommandLine parsed = parseCommandLine(rawLine);
            if (!parsed.valid) {
                continue;
            }

            if (!supportedCommands.contains(parsed.commandName)) {
                success = false;
                logs << QObject::tr("Unsupported command: %1").arg(parsed.commandName);
                break;
            }

            std::vector<std::wstring> nativeParts;
            nativeParts.reserve(parsed.argumentText.isEmpty() ? 1u : 2u);
            nativeParts.emplace_back(parsed.commandName.toStdWString());
            if (!parsed.argumentText.isEmpty()) {
                nativeParts.emplace_back(parsed.argumentText.toStdWString());
            }

            try {
                state = ExecuteCommand(state, nativeParts);
                logs << QObject::tr("Executed: %1").arg(parsed.displayLine);
            } catch (const WinOperationException &exception) {
                success = false;
                logs << QObject::tr("Command failed: %1").arg(QString::fromWCharArray(exception.whatW()));
                break;
            } catch (const std::exception &exception) {
                success = false;
                logs << QObject::tr("Command failed: %1").arg(QString::fromUtf8(exception.what()));
                break;
            }
        }

        releaseState(state);

        if (logs.isEmpty()) {
            logs << QObject::tr("No commands were executed.");
            success = false;
        }

        return CommandResult{success, logs.join(QStringLiteral("\n"))};
    }
}

OperationArea::OperationArea(QWidget *parent)
    : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(10);

    auto *hintLabel = new QLabel(
        tr("Use one command per line to control Windows through the existing core module. The current automation logic targets the Chinese system labels configured in the backend."),
        this);
    hintLabel->setWordWrap(true);
    hintLabel->setObjectName(QStringLiteral("secondaryLabel"));
    rootLayout->addWidget(hintLabel);

    auto *buttonLayout = new QGridLayout();
    buttonLayout->setHorizontalSpacing(8);
    buttonLayout->setVerticalSpacing(8);

    struct TemplateButtonData {
        QString title;
        QString command;
    };

    const QList<TemplateButtonData> templates = {
        {tr("Open Settings"), QStringLiteral("opensettings")},
        {tr("Open Control Panel"), QStringLiteral("opencontrol")},
        {tr("Toggle On"), QStringLiteral("settogglestate on")},
        {tr("Toggle Off"), QStringLiteral("settogglestate off")}
    };

    for (int index = 0; index < templates.size(); ++index) {
        auto *button = new QPushButton(templates[index].title, this);
        connect(button, &QPushButton::clicked, this, [this, command = templates[index].command]() {
            insertTemplate(command);
        });
        buttonLayout->addWidget(button, index / 2, index % 2);
    }

    rootLayout->addLayout(buttonLayout);

    auto *editorTitle = new QLabel(tr("Command Script"), this);
    editorTitle->setStyleSheet(QStringLiteral("font-weight: 600; background-color: transparent;"));
    rootLayout->addWidget(editorTitle);

    m_commandEditor = new QPlainTextEdit(this);
    m_commandEditor->setPlaceholderText(tr("Enter commands here, for example:\nopensettings\nsetcontainer Bluetooth\nclickcontainer Bluetooth"));
    m_commandEditor->setMinimumHeight(96);
    m_commandEditor->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_commandEditor->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    rootLayout->addWidget(m_commandEditor);

    auto *actionLayout = new QHBoxLayout();
    actionLayout->setContentsMargins(0, 0, 0, 0);
    actionLayout->setSpacing(10);

    m_statusLabel = new QLabel(tr("Ready for automation commands."), this);
    m_statusLabel->setObjectName(QStringLiteral("secondaryLabel"));
    actionLayout->addWidget(m_statusLabel, 1);

    m_executeButton = new QPushButton(tr("Run Commands"), this);
    m_executeButton->setObjectName(QStringLiteral("primaryButton"));
    connect(m_executeButton, &QPushButton::clicked, this, &OperationArea::executeCommands);
    actionLayout->addWidget(m_executeButton, 0, Qt::AlignRight);

    rootLayout->addLayout(actionLayout);

    auto *logTitle = new QLabel(tr("Execution Panel"), this);
    logTitle->setStyleSheet(QStringLiteral("font-weight: 600; background-color: transparent;"));
    rootLayout->addWidget(logTitle);

    m_logViewer = new QPlainTextEdit(this);
    m_logViewer->setReadOnly(true);
    m_logViewer->setPlaceholderText(tr("Execution results will appear here."));
    m_logViewer->setMinimumHeight(140);
    m_logViewer->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_logViewer->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_logViewer->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_logViewer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_logViewer->setStyleSheet(QStringLiteral(
        "QPlainTextEdit {"
        " background-color: #0F172A;"
        " color: #E2E8F0;"
        " border: 1px solid #1E293B;"
        " border-radius: 12px;"
        " padding: 10px;"
        " font-family: 'Consolas';"
        " font-size: 10pt;"
        " }"));
    rootLayout->addWidget(m_logViewer, 1);
}

void OperationArea::setCommandScript(const QString &script) {
    const QString normalizedScript = script.trimmed();
    m_commandEditor->setPlainText(normalizedScript);
    m_commandEditor->setFocus();
    m_commandEditor->moveCursor(QTextCursor::End);

    if (!normalizedScript.isEmpty()) {
        m_logViewer->appendPlainText(tr("[Panel] Assistant commands loaded."));
        updateStatus(tr("Commands loaded from the assistant."), true);
    }
}

void OperationArea::runLoadedCommands() {
    executeCommands();
}

void OperationArea::executeCommands() {
    const QString script = m_commandEditor->toPlainText();
    if (script.trimmed().isEmpty()) {
        updateStatus(tr("Enter at least one command first."), false);
        return;
    }

    emit commandStarted(script);
    m_executeButton->setEnabled(false);
    m_logViewer->appendPlainText(tr("[Panel] Starting command execution..."));
    updateStatus(tr("Running commands..."), true);

    auto *watcher = new QFutureWatcher<CommandResult>(this);
    connect(watcher, &QFutureWatcher<CommandResult>::finished, this, [this, watcher]() {
        const CommandResult result = watcher->result();
        m_executeButton->setEnabled(true);
        updateStatus(result.success ? tr("Command run finished.") : tr("Command run failed."), result.success);
        m_logViewer->appendPlainText(result.summary + QStringLiteral("\n"));
        emit commandFinished(result.summary, result.success);
        watcher->deleteLater();
    });

    watcher->setFuture(QtConcurrent::run([script]() {
        return runCommandScript(script);
    }));
}

void OperationArea::insertTemplate(const QString &templateText) {
    if (!m_commandEditor->toPlainText().trimmed().isEmpty()) {
        m_commandEditor->appendPlainText(QString());
    }
    m_commandEditor->appendPlainText(templateText);
    m_commandEditor->setFocus();
}

void OperationArea::updateStatus(const QString &text, const bool success) {
    m_statusLabel->setText(success
        ? tr("● %1").arg(text)
        : tr("● %1").arg(text));
    m_statusLabel->setStyleSheet(success
        ? QStringLiteral("color: #2563EB; font-weight: 600; background-color: #EFF6FF; border: 1px solid #BFDBFE; border-radius: 10px; padding: 6px 10px;")
        : QStringLiteral("color: #B91C1C; font-weight: 600; background-color: #FEF2F2; border: 1px solid #FECACA; border-radius: 10px; padding: 6px 10px;"));
}

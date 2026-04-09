#include "MainWindow.h"

#include <QDateTime>
#include <QEasingCurve>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSettings>
#include <QSplitter>
#include <QVBoxLayout>

#include "ChatArea.h"
#include "ConversationManager.h"
#include "HttpService/AIService.h"

namespace {
    QString makeDefaultConversationName() {
        return QObject::tr("Conversation %1").arg(QDateTime::currentDateTime().toString(QStringLiteral("MM-dd hh:mm")));
    }
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {
    setupUi();
    loadSettings();
    refreshConversationList();
}

void MainWindow::showSettingsDialog() {
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Connection Settings"));

    auto *layout = new QVBoxLayout(&dialog);
    auto *descriptionLabel = new QLabel(
        tr("Set the agent identifiers used by the HTTP core module. The Bot ID is required before creating a new conversation."),
        &dialog);
    descriptionLabel->setWordWrap(true);
    layout->addWidget(descriptionLabel);

    QSettings settings(QStringLiteral("WinGuider"), QStringLiteral("WinGuider"));

    auto *formLayout = new QFormLayout();
    auto *botIdEdit = new QLineEdit(
        settings.value(
            QStringLiteral("botId"),
            WinGuider::Core::HttpService::AIService::DEFAULT_BOT_ID).toString(),
        &dialog);
    botIdEdit->setPlaceholderText(tr("Required for AI requests"));
    auto *userIdEdit = new QLineEdit(settings.value(QStringLiteral("userId"), QStringLiteral("desktop-user")).toString(), &dialog);
    userIdEdit->setPlaceholderText(tr("Optional desktop user label"));

    formLayout->addRow(tr("Bot ID"), botIdEdit);
    formLayout->addRow(tr("User ID"), userIdEdit);
    layout->addLayout(formLayout);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttonBox);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    settings.setValue(QStringLiteral("botId"), botIdEdit->text().trimmed());
    settings.setValue(QStringLiteral("userId"), userIdEdit->text().trimmed());
    loadSettings();
}

void MainWindow::toggleSidebar() {
    if (m_sidebarFrame == nullptr || m_sidebarAnimation == nullptr) {
        return;
    }

    m_sidebarAnimation->stop();

    const bool willShow = !m_isSidebarVisible;
    m_isSidebarVisible = willShow;
    m_toggleSidebarButton->setText(willShow ? tr("Hide History") : tr("Show History"));

    if (willShow) {
        m_sidebarFrame->show();
        m_sidebarAnimation->setStartValue(0);
        m_sidebarAnimation->setEndValue(m_sidebarExpandedWidth);
    } else {
        m_sidebarExpandedWidth = qMax(240, m_sidebarFrame->width());
        m_sidebarAnimation->setStartValue(m_sidebarFrame->width());
        m_sidebarAnimation->setEndValue(0);
    }

    m_sidebarAnimation->start();
}

void MainWindow::createConversation() {
    if (m_chatArea->botId().trimmed().isEmpty()) {
        showSettingsDialog();
        if (m_chatArea->botId().trimmed().isEmpty()) {
            QMessageBox::information(this, tr("Bot ID Required"), tr("Please set the Bot ID before creating a conversation."));
            return;
        }
    }

    bool accepted = false;
    const QString conversationName = QInputDialog::getText(
        this,
        tr("Create Conversation"),
        tr("Conversation name"),
        QLineEdit::Normal,
        makeDefaultConversationName(),
        &accepted).trimmed();

    if (!accepted) {
        return;
    }

    const auto result = WinGuider::Core::ConversationManager::ConversationManager::instance().createConversation(
        m_chatArea->botId(),
        conversationName);

    if (!result.success) {
        QMessageBox::warning(this, tr("Conversation Error"), result.message.isEmpty() ? tr("Unable to create the conversation.") : result.message);
        return;
    }

    refreshConversationList(result.conversation.id);
    m_chatArea->addSystemMessage(result.message);
}

void MainWindow::deleteCurrentConversation() {
    QListWidgetItem *item = m_conversationList->currentItem();
    if (item == nullptr) {
        return;
    }

    const QString conversationId = item->data(Qt::UserRole).toString();
    const QString conversationName = item->text();
    if (QMessageBox::question(
            this,
            tr("Delete Conversation"),
            tr("Delete \"%1\" from the conversation history?").arg(conversationName)) != QMessageBox::Yes) {
        return;
    }

    const auto result = WinGuider::Core::ConversationManager::ConversationManager::instance().deleteConversation(conversationId);
    if (!result.success) {
        QMessageBox::warning(this, tr("Delete Failed"), result.message.isEmpty() ? tr("Unable to delete the selected conversation.") : result.message);
        return;
    }

    refreshConversationList();
    m_chatArea->addSystemMessage(result.message);
}

void MainWindow::activateConversation(QListWidgetItem *item) {
    if (item == nullptr) {
        updateHeaderTitle(QString());
        m_chatArea->setConversation(QString(), QString());
        return;
    }

    const QString conversationId = item->data(Qt::UserRole).toString();
    const QString conversationName = item->text();
    updateHeaderTitle(conversationName);
    m_chatArea->setConversation(conversationId, conversationName);
}

void MainWindow::setupUi() {
    resize(1280, 820);
    setWindowTitle(tr("WinGuider"));

    auto *central = new QWidget(this);
    setCentralWidget(central);

    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(16, 16, 16, 16);
    rootLayout->setSpacing(12);

    auto *headerFrame = new QFrame(central);
    headerFrame->setObjectName(QStringLiteral("panelFrame"));
    auto *headerLayout = new QHBoxLayout(headerFrame);
    headerLayout->setContentsMargins(12, 10, 12, 10);

    auto *settingsButton = new QPushButton(tr("Settings"), headerFrame);
    connect(settingsButton, &QPushButton::clicked, this, &MainWindow::showSettingsDialog);
    headerLayout->addWidget(settingsButton, 0, Qt::AlignLeft);

    m_titleLabel = new QLabel(tr("No Conversation"), headerFrame);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(QStringLiteral("font-size: 14pt; font-weight: 600;"));
    headerLayout->addWidget(m_titleLabel, 1);

    m_toggleSidebarButton = new QPushButton(tr("Hide History"), headerFrame);
    connect(m_toggleSidebarButton, &QPushButton::clicked, this, &MainWindow::toggleSidebar);
    headerLayout->addWidget(m_toggleSidebarButton, 0, Qt::AlignRight);

    rootLayout->addWidget(headerFrame);

    auto *splitter = new QSplitter(Qt::Horizontal, central);
    rootLayout->addWidget(splitter, 1);

    m_chatArea = new ChatArea(splitter);
    splitter->addWidget(m_chatArea);

    m_sidebarFrame = new QFrame(splitter);
    m_sidebarFrame->setObjectName(QStringLiteral("panelFrame"));
    m_sidebarFrame->setMinimumWidth(0);
    m_sidebarFrame->setMaximumWidth(m_sidebarExpandedWidth);
    auto *sidebarLayout = new QVBoxLayout(m_sidebarFrame);
    sidebarLayout->setContentsMargins(12, 12, 12, 12);
    sidebarLayout->setSpacing(10);

    auto *sidebarHeaderLayout = new QHBoxLayout();
    auto *historyLabel = new QLabel(tr("Conversation History"), m_sidebarFrame);
    historyLabel->setStyleSheet(QStringLiteral("font-weight: 600;"));
    sidebarHeaderLayout->addWidget(historyLabel);
    sidebarHeaderLayout->addStretch();

    auto *newConversationButton = new QPushButton(tr("New"), m_sidebarFrame);
    newConversationButton->setObjectName(QStringLiteral("primaryButton"));
    connect(newConversationButton, &QPushButton::clicked, this, &MainWindow::createConversation);
    sidebarHeaderLayout->addWidget(newConversationButton);

    auto *deleteConversationButton = new QPushButton(tr("Delete"), m_sidebarFrame);
    connect(deleteConversationButton, &QPushButton::clicked, this, &MainWindow::deleteCurrentConversation);
    sidebarHeaderLayout->addWidget(deleteConversationButton);

    sidebarLayout->addLayout(sidebarHeaderLayout);

    m_conversationList = new QListWidget(m_sidebarFrame);
    connect(m_conversationList, &QListWidget::itemClicked, this, &MainWindow::activateConversation);
    sidebarLayout->addWidget(m_conversationList, 1);

    auto *sidebarHint = new QLabel(tr("The list is loaded from the local conversation manager and synced with the remote AI service when possible."), m_sidebarFrame);
    sidebarHint->setWordWrap(true);
    sidebarHint->setObjectName(QStringLiteral("secondaryLabel"));
    sidebarLayout->addWidget(sidebarHint);

    splitter->addWidget(m_sidebarFrame);
    splitter->setStretchFactor(0, 4);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({920, m_sidebarExpandedWidth});

    m_sidebarAnimation = new QPropertyAnimation(m_sidebarFrame, "maximumWidth", this);
    m_sidebarAnimation->setDuration(220);
    m_sidebarAnimation->setEasingCurve(QEasingCurve::InOutCubic);
    connect(m_sidebarAnimation, &QPropertyAnimation::finished, this, [this]() {
        if (m_sidebarFrame == nullptr) {
            return;
        }

        if (!m_isSidebarVisible) {
            m_sidebarFrame->hide();
        } else {
            m_sidebarFrame->setMaximumWidth(m_sidebarExpandedWidth);
        }
    });
}

void MainWindow::loadSettings() {
    QSettings settings(QStringLiteral("WinGuider"), QStringLiteral("WinGuider"));
    const QString botId = settings.value(
        QStringLiteral("botId"),
        WinGuider::Core::HttpService::AIService::DEFAULT_BOT_ID).toString().trimmed();
    const QString userId = settings.value(QStringLiteral("userId"), QStringLiteral("desktop-user")).toString().trimmed();
    m_chatArea->setSessionSettings(botId, userId);
}

void MainWindow::refreshConversationList(const QString &preferredConversationId) {
    using WinGuider::Core::ConversationManager::Conversation;
    using WinGuider::Core::ConversationManager::ConversationManager;

    m_conversationList->clear();

    const QVector<Conversation> conversations = ConversationManager::instance().getConversations();
    for (const Conversation &conversation : conversations) {
        auto *item = new QListWidgetItem(conversation.name, m_conversationList);
        item->setData(Qt::UserRole, conversation.id);
        item->setToolTip(conversation.id);
    }

    if (m_conversationList->count() == 0) {
        updateHeaderTitle(QString());
        m_chatArea->setConversation(QString(), QString());
        m_chatArea->addSystemMessage(tr("Open Settings to configure the Bot ID, then create a conversation to start using the desktop assistant."));
        return;
    }

    QListWidgetItem *itemToActivate = nullptr;
    for (int row = 0; row < m_conversationList->count(); ++row) {
        QListWidgetItem *item = m_conversationList->item(row);
        if (!preferredConversationId.isEmpty() && item->data(Qt::UserRole).toString() == preferredConversationId) {
            itemToActivate = item;
            break;
        }
    }

    if (itemToActivate == nullptr) {
        itemToActivate = m_conversationList->item(0);
    }

    m_conversationList->setCurrentItem(itemToActivate);
    activateConversation(itemToActivate);
}

void MainWindow::updateHeaderTitle(const QString &conversationName) {
    m_titleLabel->setText(conversationName.isEmpty() ? tr("No Conversation") : conversationName);
}

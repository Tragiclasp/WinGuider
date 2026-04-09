#include "MessageView.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

MessageView::MessageView(const Role role, const QString &text, QWidget *parent)
    : QWidget(parent), m_role(role) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);

    auto *rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(10);

    auto *badgeLabel = new QLabel(this);
    badgeLabel->setAlignment(Qt::AlignCenter);
    badgeLabel->setFixedSize(34, 34);
    badgeLabel->setStyleSheet(QStringLiteral("background-color: transparent; border-radius: 17px; font-weight: 700;"));

    auto *bubbleFrame = new QFrame(this);
    bubbleFrame->setObjectName(QStringLiteral("cardFrame"));
    bubbleFrame->setMaximumWidth(760);
    bubbleFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);

    auto *bubbleLayout = new QVBoxLayout(bubbleFrame);
    bubbleLayout->setContentsMargins(14, 10, 14, 10);
    bubbleLayout->setSpacing(4);

    m_titleLabel = new QLabel(bubbleFrame);
    m_titleLabel->setStyleSheet(QStringLiteral("font-weight: 600; background-color: transparent;"));

    m_contentLabel = new QLabel(bubbleFrame);
    m_contentLabel->setWordWrap(true);
    m_contentLabel->setStyleSheet(QStringLiteral("background-color: transparent;"));
    m_contentLabel->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse);
    m_contentLabel->setOpenExternalLinks(true);

    bubbleLayout->addWidget(m_titleLabel);
    bubbleLayout->addWidget(m_contentLabel);

    if (m_role == Role::User) {
        badgeLabel->setText(tr("Y"));
        badgeLabel->setStyleSheet(QStringLiteral("background-color: #DBEAFE; color: #1D4ED8; border-radius: 17px; font-weight: 700;"));
        bubbleFrame->setStyleSheet(QStringLiteral("QFrame#cardFrame { background-color: #2563EB; border: 1px solid #1D4ED8; border-radius: 16px; }"));
        m_titleLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #FFFFFF; background-color: transparent;"));
        m_contentLabel->setStyleSheet(QStringLiteral("color: #FFFFFF; background-color: transparent;"));
        m_titleLabel->setText(tr("You"));
        rootLayout->addStretch();
        rootLayout->addWidget(bubbleFrame);
        rootLayout->addWidget(badgeLabel, 0, Qt::AlignTop);
    } else {
        if (m_role == Role::Assistant) {
            badgeLabel->setText(tr("AI"));
            badgeLabel->setStyleSheet(QStringLiteral("background: #DBEAFE; color: #2563EB; border-radius: 17px; font-weight: 700;"));
            m_titleLabel->setText(tr("Assistant"));
        } else {
            badgeLabel->setText(tr("S"));
            badgeLabel->setStyleSheet(QStringLiteral("background: #E5E7EB; color: #4B5563; border-radius: 17px; font-weight: 700;"));
            m_titleLabel->setText(tr("System"));
        }

        rootLayout->addWidget(badgeLabel, 0, Qt::AlignTop);
        rootLayout->addWidget(bubbleFrame);
        rootLayout->addStretch();
    }

    setText(text);
}

void MessageView::setText(const QString &text) {
    m_contentLabel->setText(text);
}

QString MessageView::text() const {
    return m_contentLabel == nullptr ? QString() : m_contentLabel->text();
}

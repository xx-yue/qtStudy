#include "PaginationBar.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

PaginationBar::PaginationBar(QWidget *parent)
    : QWidget(parent)
{
    m_firstButton = new QPushButton(QStringLiteral("首页"), this);
    m_prevButton = new QPushButton(QStringLiteral("上一页"), this);
    m_nextButton = new QPushButton(QStringLiteral("下一页"), this);
    m_lastButton = new QPushButton(QStringLiteral("末页"), this);
    m_infoLabel = new QLabel(this);

    m_sizeCombo = new QComboBox(this);
    m_sizeCombo->addItems({QStringLiteral("10"), QStringLiteral("20"),
                           QStringLiteral("40"), QStringLiteral("60")});
    m_sizeCombo->setFixedWidth(64);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addStretch();
    layout->addWidget(m_firstButton);
    layout->addWidget(m_prevButton);
    layout->addWidget(m_infoLabel);
    layout->addWidget(m_nextButton);
    layout->addWidget(m_lastButton);
    layout->addStretch();
    layout->addWidget(new QLabel(QStringLiteral("每页"), this));
    layout->addWidget(m_sizeCombo);
    layout->addWidget(new QLabel(QStringLiteral("条"), this));

    connect(m_firstButton, &QPushButton::clicked, this, [this] { goTo(1); });
    connect(m_prevButton, &QPushButton::clicked, this, [this] { goTo(m_page - 1); });
    connect(m_nextButton, &QPushButton::clicked, this, [this] { goTo(m_page + 1); });
    connect(m_lastButton, &QPushButton::clicked, this, [this] { goTo(maxPage()); });
    // 每页条数变化: 回到第 1 页并通知页面刷新
    connect(m_sizeCombo, &QComboBox::currentIndexChanged, this, [this] {
        m_pageSize = m_sizeCombo->currentText().toInt();
        m_page = 1;
        updateWidgets();
        emit pageChanged(m_page);
    });
}

int PaginationBar::maxPage() const
{
    return qMax(1, (m_total + m_pageSize - 1) / m_pageSize);
}

void PaginationBar::goTo(int page)
{
    m_page = qBound(1, page, maxPage());
    updateWidgets();
    emit pageChanged(m_page);
}

void PaginationBar::setTotalCount(int total)
{
    m_total = total;
    if (m_page > maxPage()) {
        m_page = maxPage();
        updateWidgets();
        emit pageChanged(m_page);   // 通知页面按收敛后的页码重新查询
        return;
    }
    updateWidgets();
}

void PaginationBar::updateWidgets()
{
    m_infoLabel->setText(QStringLiteral("共 %1 条  第 %2/%3 页")
                             .arg(m_total).arg(m_page).arg(maxPage()));
    m_firstButton->setEnabled(m_page > 1);
    m_prevButton->setEnabled(m_page > 1);
    m_nextButton->setEnabled(m_page < maxPage());
    m_lastButton->setEnabled(m_page < maxPage());
}

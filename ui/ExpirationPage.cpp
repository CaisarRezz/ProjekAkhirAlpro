#include "ExpirationPage.h"
#include "ui_ExpirationPage.h"
#include "inventorymanager.h"

#include <QAbstractItemView>
#include <QColor>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLayoutItem>
#include <QSpacerItem>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace {

struct StatusPalette {
    QString textColor;
    QString bgColor;
    QString borderColor;
};

StatusPalette paletteForStatus(ExpirationStatus status)
{
    switch (status) {
    case ExpirationStatus::Expired:
        return {QStringLiteral("#B91C1C"), QStringLiteral("#FEE2E2"), QStringLiteral("#FCA5A5")};
    case ExpirationStatus::Critical:
        return {QStringLiteral("#C2410C"), QStringLiteral("#FFEDD5"), QStringLiteral("#FDBA74")};
    case ExpirationStatus::Warning:
        return {QStringLiteral("#A16207"), QStringLiteral("#FEF9C3"), QStringLiteral("#FDE047")};
    case ExpirationStatus::Safe:
        return {QStringLiteral("#15803D"), QStringLiteral("#DCFCE7"), QStringLiteral("#86EFAC")};
    }
    return {QStringLiteral("#15803D"), QStringLiteral("#DCFCE7"), QStringLiteral("#86EFAC")};
}

QString formatQuantity(double quantity, const QString &unit)
{
    const QString qtyStr = QString::number(quantity, 'g', 6);
    if (unit.trimmed().isEmpty()) {
        return qtyStr;
    }
    return QStringLiteral("%1 %2").arg(qtyStr, unit.trimmed());
}

QString formatRemainingDays(int remainingDays)
{
    if (remainingDays < 0) {
        const int overdue = -remainingDays;
        return overdue == 1 ? QStringLiteral("1 day overdue")
                            : QStringLiteral("%1 days overdue").arg(overdue);
    }
    if (remainingDays == 0) {
        return QStringLiteral("Expires today");
    }
    if (remainingDays == 1) {
        return QStringLiteral("1 day left");
    }
    return QStringLiteral("%1 days left").arg(remainingDays);
}

} // namespace

ExpirationPage::ExpirationPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ExpirationPage)
{
    ui->setupUi(this);
    applyStyles();
    refreshMonitor();
}

ExpirationPage::~ExpirationPage()
{
    delete ui;
}

void ExpirationPage::setInventoryManager(InventoryManager *manager)
{
    if (m_inventoryManager == manager) {
        refreshMonitor();
        return;
    }

    if (m_inventoryManager) {
        disconnect(m_inventoryManager, &InventoryManager::inventoryChanged,
                   this, &ExpirationPage::refreshMonitor);
    }

    m_inventoryManager = manager;

    if (m_inventoryManager) {
        connect(m_inventoryManager, &InventoryManager::inventoryChanged,
                this, &ExpirationPage::refreshMonitor);
    }

    refreshMonitor();
}

void ExpirationPage::refreshMonitor()
{
    clearGroupCards();

    const QVector<FoodItem> items = m_inventoryManager ? m_inventoryManager->getAllItems()
                                                       : QVector<FoodItem>{};
    const ExpirationMonitorGroups groups = ExpirationChecker::getMonitorGroups(items);

    addGroupCard(QStringLiteral("Expired"),
                 QStringLiteral("Past expiration date"),
                 ExpirationStatus::Expired,
                 groups.expired);

    addGroupCard(QStringLiteral("Critical"),
                 QStringLiteral("0 to 3 days remaining"),
                 ExpirationStatus::Critical,
                 groups.critical);

    addGroupCard(QStringLiteral("Warning"),
                 QStringLiteral("4 to 7 days remaining"),
                 ExpirationStatus::Warning,
                 groups.warning);

    addGroupCard(QStringLiteral("Safe"),
                 QStringLiteral("More than 7 days remaining"),
                 ExpirationStatus::Safe,
                 groups.safe);

    ui->groupsContainerLayout->addStretch(1);
}

void ExpirationPage::clearGroupCards()
{
    while (QLayoutItem *item = ui->groupsContainerLayout->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            widget->hide();
            widget->setParent(nullptr);
            widget->deleteLater();
        }
        delete item;
    }
}

void ExpirationPage::addGroupCard(const QString &title,
                                  const QString &subtitle,
                                  ExpirationStatus status,
                                  const QVector<ExpirationRecord> &records)
{
    const StatusPalette palette = paletteForStatus(status);

    auto *card = new QFrame(ui->scrollGroupsContents);
    card->setObjectName(QStringLiteral("expirationGroupCard"));
    card->setStyleSheet(QStringLiteral(
        "QFrame#expirationGroupCard {"
        "  background-color: #FFFFFF;"
        "  border: 1px solid #E5E7EB;"
        "  border-radius: 12px;"
        "}"
    ));

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(20, 16, 20, 16);
    cardLayout->setSpacing(12);

    // Group header row
    auto *headerLayout = new QHBoxLayout();
    headerLayout->setSpacing(10);

    auto *statusBadge = new QLabel(title, card);
    statusBadge->setStyleSheet(QStringLiteral(
        "QLabel {"
        "  color: %1;"
        "  background-color: %2;"
        "  border: 1px solid %3;"
        "  border-radius: 10px;"
        "  padding: 3px 10px;"
        "  font-size: 12px;"
        "  font-weight: 700;"
        "}"
    ).arg(palette.textColor, palette.bgColor, palette.borderColor));

    auto *subtitleLabel = new QLabel(subtitle, card);
    subtitleLabel->setStyleSheet(QStringLiteral("font-size: 12px; color: #6B7280;"));

    const int count = static_cast<int>(records.size());
    const QString countText = (count == 1) ? QStringLiteral("1 item")
                                           : QStringLiteral("%1 items").arg(count);
    auto *countLabel = new QLabel(countText, card);
    countLabel->setStyleSheet(QStringLiteral(
        "font-size: 12px; font-weight: 600; color: #374151;"
    ));

    headerLayout->addWidget(statusBadge);
    headerLayout->addWidget(subtitleLabel);
    headerLayout->addStretch(1);
    headerLayout->addWidget(countLabel);
    cardLayout->addLayout(headerLayout);

    if (records.isEmpty()) {
        auto *emptyLabel = new QLabel(QStringLiteral("No food items in this category."), card);
        emptyLabel->setStyleSheet(QStringLiteral(
            "font-size: 13px; color: #9CA3AF; padding: 8px 4px;"
        ));
        cardLayout->addWidget(emptyLabel);
    } else {
        auto *table = new QTableWidget(count, 4, card);
        table->setHorizontalHeaderLabels({
            QStringLiteral("Food Name"),
            QStringLiteral("Quantity"),
            QStringLiteral("Expiration Date"),
            QStringLiteral("Remaining Days")
        });

        table->verticalHeader()->setVisible(false);
        table->verticalHeader()->setDefaultSectionSize(42);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionMode(QAbstractItemView::NoSelection);
        table->setFocusPolicy(Qt::NoFocus);
        table->setShowGrid(false);
        table->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

        QHeaderView *header = table->horizontalHeader();
        header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        header->setHighlightSections(false);
        header->setSectionResizeMode(0, QHeaderView::Stretch);
        header->setSectionResizeMode(1, QHeaderView::Fixed);
        header->setSectionResizeMode(2, QHeaderView::Fixed);
        header->setSectionResizeMode(3, QHeaderView::Fixed);

        table->setColumnWidth(1, 140);
        table->setColumnWidth(2, 160);
        table->setColumnWidth(3, 160);

        table->setStyleSheet(QStringLiteral(
            "QTableWidget {"
            "  background-color: #FFFFFF;"
            "  border: none;"
            "  font-size: 13px;"
            "}"
            "QTableWidget::item {"
            "  padding: 6px 8px;"
            "  border-bottom: 1px solid #F3F4F6;"
            "}"
            "QHeaderView::section {"
            "  background-color: #F8FAFC;"
            "  color: #6B7280;"
            "  font-size: 12px;"
            "  font-weight: 600;"
            "  padding: 8px;"
            "  border: none;"
            "  border-top: 1px solid #E5E7EB;"
            "  border-bottom: 1px solid #E5E7EB;"
            "}"
        ));

        for (int row = 0; row < count; ++row) {
            const ExpirationRecord &record = records.at(row);

            auto *nameItem = new QTableWidgetItem(record.name);
            QFont nameFont = nameItem->font();
            nameFont.setWeight(QFont::DemiBold);
            nameItem->setFont(nameFont);
            nameItem->setForeground(QColor(QStringLiteral("#111827")));

            auto *qtyItem = new QTableWidgetItem(formatQuantity(record.quantity, record.unit));
            qtyItem->setForeground(QColor(QStringLiteral("#4B5563")));

            auto *dateItem = new QTableWidgetItem(
                record.expirationDate.toString(QStringLiteral("MMM dd, yyyy")));
            dateItem->setForeground(QColor(QStringLiteral("#4B5563")));

            auto *daysItem = new QTableWidgetItem(formatRemainingDays(record.remainingDays));
            QFont daysFont = daysItem->font();
            daysFont.setWeight(QFont::DemiBold);
            daysItem->setFont(daysFont);
            daysItem->setForeground(QColor(palette.textColor));

            table->setItem(row, 0, nameItem);
            table->setItem(row, 1, qtyItem);
            table->setItem(row, 2, dateItem);
            table->setItem(row, 3, daysItem);
        }

        const int headerHeight = table->horizontalHeader()->sizeHint().height();
        const int totalHeight = headerHeight + (count * 42) + 4;
        table->setMinimumHeight(totalHeight);
        table->setMaximumHeight(totalHeight);

        cardLayout->addWidget(table);
    }

    ui->groupsContainerLayout->addWidget(card);
}

void ExpirationPage::applyStyles()
{
    setStyleSheet(QStringLiteral(R"(
        QLabel#lblExpirationTitle {
            font-size: 24px;
            font-weight: 700;
            color: #111827;
        }
        QLabel#lblExpirationSubtitle {
            font-size: 13px;
            color: #6B7280;
        }
        QScrollArea#scrollAreaGroups,
        QWidget#scrollGroupsContents {
            background-color: transparent;
        }
    )"));
}

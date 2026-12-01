#include "InventoryPage.h"
#include "ui_InventoryPage.h"
#include "addfooddialog.h"
#include "inventorymanager.h"

#include <QAbstractItemView>
#include <QDate>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidgetItem>
#include <QWidget>

InventoryPage::InventoryPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::InventoryPage)
{
    ui->setupUi(this);
    setupInventory();
}

InventoryPage::~InventoryPage()
{
    delete ui;
}

void InventoryPage::setInventoryManager(InventoryManager *manager)
{
    if (m_inventoryManager == manager) {
        refreshInventory();
        return;
    }

    if (m_inventoryManager) {
        disconnect(m_inventoryManager, &InventoryManager::inventoryChanged,
                   this, &InventoryPage::refreshInventory);
    }

    m_inventoryManager = manager;

    if (m_inventoryManager) {
        connect(m_inventoryManager, &InventoryManager::inventoryChanged,
                this, &InventoryPage::refreshInventory);
    }

    refreshInventory();
}

void InventoryPage::setupInventory()
{
    ui->tableInventory->setColumnCount(6);
    ui->tableInventory->setHorizontalHeaderLabels({
        QStringLiteral("Food Name"),
        QStringLiteral("Category"),
        QStringLiteral("Quantity"),
        QStringLiteral("Unit"),
        QStringLiteral("Expiration Date"),
        QStringLiteral("Actions")
    });

    ui->tableInventory->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    ui->tableInventory->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    ui->tableInventory->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    ui->tableInventory->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    ui->tableInventory->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    ui->tableInventory->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
    ui->tableInventory->setColumnWidth(5, 150);

    ui->tableInventory->verticalHeader()->setVisible(false);
    ui->tableInventory->verticalHeader()->setDefaultSectionSize(44);
    ui->tableInventory->setAlternatingRowColors(true);
    ui->tableInventory->setShowGrid(false);
    ui->tableInventory->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableInventory->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableInventory->setFocusPolicy(Qt::NoFocus);

    ui->tableInventory->setStyleSheet(QStringLiteral(
        "QTableWidget {"
        " background: white;"
        " border: none;"
        " color: #374151;"
        "}"
        "QHeaderView::section {"
        " background-color: #f9fafb;"
        " color: #6b7280;"
        " padding: 12px 8px;"
        " border: none;"
        " border-bottom: 1px solid #e5e7eb;"
        " font-weight: 600;"
        "}"
        "QTableWidget::item {"
        " padding: 8px;"
        " border-bottom: 1px solid #f3f4f6;"
        "}"
        "QTableWidget::item:selected {"
        " background-color: #dcfce7;"
        " color: #166534;"
        "}"
    ));

    connect(ui->btnAddFood, &QPushButton::clicked, this, &InventoryPage::handleAddFood);
    connect(ui->txtSearchFood, &QLineEdit::textChanged, this, &InventoryPage::refreshInventory);

    updateInventorySummary(0, 0);
}

void InventoryPage::refreshInventory()
{
    ui->tableInventory->clearContents();
    ui->tableInventory->setRowCount(0);

    if (!m_inventoryManager) {
        updateInventorySummary(0, 0);
        return;
    }

    const int totalCount = m_inventoryManager->getTotalItems();
    const QString query = ui->txtSearchFood->text();
    const QVector<FoodItem> items = m_inventoryManager->searchItems(query);

    for (const FoodItem &item : items) {
        appendInventoryRow(item);
    }

    updateInventorySummary(static_cast<int>(items.size()), totalCount);
}

void InventoryPage::appendInventoryRow(const FoodItem &item)
{
    const int row = ui->tableInventory->rowCount();
    ui->tableInventory->insertRow(row);

    auto *nameItem = new QTableWidgetItem(item.name);
    nameItem->setData(Qt::UserRole, item.id);
    ui->tableInventory->setItem(row, 0, nameItem);

    ui->tableInventory->setItem(row, 1, new QTableWidgetItem(item.category));

    auto *quantityItem = new QTableWidgetItem(QString::number(item.quantity, 'g', 6));
    quantityItem->setTextAlignment(Qt::AlignCenter);
    ui->tableInventory->setItem(row, 2, quantityItem);

    ui->tableInventory->setItem(row, 3, new QTableWidgetItem(item.unit));

    const QString formattedDate = item.expirationDate.toString(QStringLiteral("MMM dd, yyyy"));
    ui->tableInventory->setItem(row, 4, new QTableWidgetItem(formattedDate));

    setupInventoryRowActions(row, item);
}

void InventoryPage::setupInventoryRowActions(int row, const FoodItem &item)
{
    auto *actionWidget = new QWidget();
    auto *layout = new QHBoxLayout(actionWidget);

    layout->setContentsMargins(4, 2, 4, 2);
    layout->setSpacing(6);

    auto *editButton = new QPushButton(QStringLiteral("Edit"), actionWidget);
    auto *deleteButton = new QPushButton(QStringLiteral("Delete"), actionWidget);
    editButton->setCursor(Qt::PointingHandCursor);
    deleteButton->setCursor(Qt::PointingHandCursor);

    editButton->setStyleSheet(QStringLiteral(
        "QPushButton {"
        " color: #16a34a;"
        " background: #f0fdf4;"
        " border: 1px solid #bbf7d0;"
        " border-radius: 5px;"
        " padding: 5px 10px;"
        "}"
        "QPushButton:hover { background: #dcfce7; }"
    ));

    deleteButton->setStyleSheet(QStringLiteral(
        "QPushButton {"
        " color: #dc2626;"
        " background: #fef2f2;"
        " border: 1px solid #fecaca;"
        " border-radius: 5px;"
        " padding: 5px 10px;"
        "}"
        "QPushButton:hover { background: #fee2e2; }"
    ));

    layout->addWidget(editButton);
    layout->addWidget(deleteButton);

    ui->tableInventory->setCellWidget(row, 5, actionWidget);

    connect(editButton, &QPushButton::clicked, this, [this, item]() {
        handleEditFood(item);
    });

    connect(deleteButton, &QPushButton::clicked, this, [this, item]() {
        handleDeleteFood(item);
    });
}

void InventoryPage::handleAddFood()
{
    if (!m_inventoryManager) {
        return;
    }

    AddFoodDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    FoodItem newItem;
    newItem.name = dialog.getFoodName();
    newItem.category = dialog.getCategory();
    newItem.quantity = dialog.getQuantity();
    newItem.unit = dialog.getUnit();
    newItem.purchaseDate = dialog.getPurchaseDate();
    newItem.expirationDate = dialog.getExpirationDate();

    const InventoryResult result = m_inventoryManager->addItem(newItem);
    if (!result.success) {
        QMessageBox::warning(this, QStringLiteral("Add Food Failed"), result.message);
    }
}

void InventoryPage::handleEditFood(const FoodItem &item)
{
    if (!m_inventoryManager) {
        return;
    }

    AddFoodDialog dialog(this);
    dialog.setFoodData(item.name,
                       item.category,
                       item.quantity,
                       item.unit,
                       item.expirationDate,
                       item.purchaseDate);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    FoodItem updatedItem = item;
    updatedItem.name = dialog.getFoodName();
    updatedItem.category = dialog.getCategory();
    updatedItem.quantity = dialog.getQuantity();
    updatedItem.unit = dialog.getUnit();
    updatedItem.purchaseDate = dialog.getPurchaseDate();
    updatedItem.expirationDate = dialog.getExpirationDate();

    const InventoryResult result = m_inventoryManager->updateItem(updatedItem);
    if (!result.success) {
        QMessageBox::warning(this, QStringLiteral("Update Food Failed"), result.message);
    }
}

void InventoryPage::handleDeleteFood(const FoodItem &item)
{
    if (!m_inventoryManager) {
        return;
    }

    const QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        QStringLiteral("Delete Food"),
        QStringLiteral("Are you sure you want to delete \"%1\"?").arg(item.name),
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply != QMessageBox::Yes) {
        return;
    }

    const InventoryResult result = m_inventoryManager->deleteItem(item.id);
    if (!result.success) {
        QMessageBox::warning(this, QStringLiteral("Delete Food Failed"), result.message);
    }
}

void InventoryPage::updateInventorySummary(int visibleCount, int totalCount)
{
    const QString noun = (totalCount == 1) ? QStringLiteral("item") : QStringLiteral("items");
    ui->lblHouseholdCount->setText(
        QStringLiteral("%1 %2 in your household").arg(totalCount).arg(noun)
    );

    if (ui->txtSearchFood->text().trimmed().isEmpty()) {
        const QString visibleNoun = (visibleCount == 1) ? QStringLiteral("item") : QStringLiteral("items");
        ui->lblShowingCount->setText(
            QStringLiteral("Showing all %1 %2").arg(visibleCount).arg(visibleNoun)
        );
    } else {
        ui->lblShowingCount->setText(
            QStringLiteral("Showing %1 of %2 items").arg(visibleCount).arg(totalCount)
        );
    }
}

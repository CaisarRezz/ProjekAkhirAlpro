#ifndef INVENTORYPAGE_H
#define INVENTORYPAGE_H

#include "models/FoodItem.h"

#include <QWidget>

class InventoryManager;

QT_BEGIN_NAMESPACE
namespace Ui {
class InventoryPage;
}
QT_END_NAMESPACE

/**
 * @brief Inventory management page for viewing, searching, adding, editing, and deleting food batches.
 */
class InventoryPage : public QWidget
{
    Q_OBJECT

public:
    explicit InventoryPage(QWidget *parent = nullptr);
    ~InventoryPage() override;

    /**
     * @brief Connects the inventory page to an InventoryManager instance for live CRUD and persistence.
     */
    void setInventoryManager(InventoryManager *manager);

public slots:
    /**
     * @brief Reloads table rows and summary counters from InventoryManager using the current search filter.
     */
    void refreshInventory();

private:
    void setupInventory();
    void appendInventoryRow(const FoodItem &item);
    void setupInventoryRowActions(int row, const FoodItem &item);
    void updateInventorySummary(int visibleCount, int totalCount);
    void handleAddFood();
    void handleEditFood(const FoodItem &item);
    void handleDeleteFood(const FoodItem &item);

    Ui::InventoryPage *ui;
    InventoryManager *m_inventoryManager = nullptr;
};

#endif // INVENTORYPAGE_H

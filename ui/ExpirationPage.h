#ifndef EXPIRATIONPAGE_H
#define EXPIRATIONPAGE_H

#include "expirationchecker.h"

#include <QVector>
#include <QWidget>

class InventoryManager;

namespace Ui {
class ExpirationPage;
}

/**
 * @brief Expiration Monitor page displaying food batches grouped into
 *        Expired, Critical, Warning, and Safe urgency sections.
 */
class ExpirationPage : public QWidget
{
    Q_OBJECT

public:
    explicit ExpirationPage(QWidget *parent = nullptr);
    ~ExpirationPage() override;

    /**
     * @brief Connects this page to InventoryManager for automatic updates.
     */
    void setInventoryManager(InventoryManager *manager);

public slots:
    /**
     * @brief Reloads classified expiration groups from InventoryManager via ExpirationChecker.
     */
    void refreshMonitor();

private:
    void applyStyles();
    void clearGroupCards();
    void addGroupCard(const QString &title,
                      const QString &subtitle,
                      ExpirationStatus status,
                      const QVector<ExpirationRecord> &records);

    Ui::ExpirationPage *ui;
    InventoryManager *m_inventoryManager = nullptr;
};

#endif // EXPIRATIONPAGE_H

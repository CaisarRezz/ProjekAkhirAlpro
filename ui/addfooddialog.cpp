#include "addfooddialog.h"
#include "ui_addfooddialog.h"

#include <QCalendarWidget>
#include <QPoint>
#include <QToolButton>
#include <QApplication>
#include <QDate>
#include <QDateEdit>
#include <QIcon>
#include <QKeyEvent>
#include <QMessageBox>
#include <QPainter>

#include <QPixmap>

namespace {

// Draws a minimalist calendar icon for the date picker buttons.
QIcon createCalendarIcon(const QColor &color)
{
    QPixmap pixmap(18, 18);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);

    painter.drawRoundedRect(QRectF(2.5, 4.0, 13.0, 11.5), 2.0, 2.0);
    painter.drawLine(QPointF(2.5, 7.8), QPointF(15.5, 7.8));
    painter.drawLine(QPointF(6.0, 2.2), QPointF(6.0, 4.8));
    painter.drawLine(QPointF(12.0, 2.2), QPointF(12.0, 4.8));

    return QIcon(pixmap);
}

void openDatePopup(QDateEdit *dateEdit, QToolButton *calendarButton)
{
    if (!dateEdit || !calendarButton) {
        return;
    }

    QCalendarWidget *calendar = new QCalendarWidget(dateEdit);

    calendar->setWindowFlags(Qt::Popup);
    calendar->setAttribute(Qt::WA_DeleteOnClose);
    calendar->setSelectedDate(dateEdit->date());

    QObject::connect(
        calendar,
        &QCalendarWidget::clicked,
        dateEdit,
        [dateEdit, calendar](const QDate &date) {
            dateEdit->setDate(date);
            calendar->close();
        }
        );

    calendar->move(
        calendarButton->mapToGlobal(
            QPoint(0, calendarButton->height())
            )
        );

    calendar->show();
}

} // namespace

AddFoodDialog::AddFoodDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AddFoodDialog)
{
    ui->setupUi(this);
    // biar kalo teken enter ga langsung ke close
    ui->btnAddFood->setAutoDefault(false);
    ui->btnAddFood->setDefault(false);

    ui->btnCancel->setAutoDefault(false);
    ui->btnCancel->setDefault(false);

    // Mengisi pilihan kategori
    ui->comboCategory->addItems({
        QStringLiteral("Vegetables"),
        QStringLiteral("Fruits"),
        QStringLiteral("Dairy"),
        QStringLiteral("Meat & Seafood"),
        QStringLiteral("Grains"),
        QStringLiteral("Others")
    });

    // Mengisi pilihan satuan
    ui->comboUnit->addItems({
        QStringLiteral("bag"),
        QStringLiteral("cups"),
        QStringLiteral("pieces"),
        QStringLiteral("kg"),
        QStringLiteral("grams"),
        QStringLiteral("Liter"),
        QStringLiteral("bottles"),
        QStringLiteral("packs")
    });

    // Mengatur tanggal awal
    ui->datePurchase->setDate(QDate::currentDate());
    ui->dateExpiration->setDate(QDate::currentDate());

    // Mengaktifkan kalender popup
    ui->datePurchase->setCalendarPopup(true);
    ui->dateExpiration->setCalendarPopup(true);

    // Menyembunyikan tombol naik/turun tanggal
    ui->datePurchase->setButtonSymbols(QAbstractSpinBox::NoButtons);
    ui->dateExpiration->setButtonSymbols(QAbstractSpinBox::NoButtons);

    // Set calendar icons and connect calendar buttons to open each QDateEdit popup.
    const QIcon calendarIcon = createCalendarIcon(QColor(QStringLiteral("#2E8B57")));
    ui->btnPurchaseCalendar->setIcon(calendarIcon);
    ui->btnExpirationCalendar->setIcon(calendarIcon);
    connect(ui->btnPurchaseCalendar, &QToolButton::clicked, this, [this]() {
        openDatePopup(ui->datePurchase, ui->btnPurchaseCalendar);
    });
    connect(ui->btnExpirationCalendar, &QToolButton::clicked, this, [this]() {
        openDatePopup(ui->dateExpiration, ui->btnExpirationCalendar);
    });

    // Tombol Cancel
    connect(ui->btnCancel, &QPushButton::clicked,
            this, &QDialog::reject);

    // Tombol Add Food
    connect(ui->btnAddFood, &QPushButton::clicked,
            this, &AddFoodDialog::onAddFoodClicked);
}

AddFoodDialog::~AddFoodDialog()
{
    delete ui;
}

// Validasi ketika tombol Add Food ditekan
void AddFoodDialog::onAddFoodClicked()
{
    const QString foodName = ui->inputFoodName->text().trimmed();

    if (foodName.isEmpty()) {
        QMessageBox::warning(
            this,
            QStringLiteral("Input Required"),
            QStringLiteral("Please enter the food name.")
        );
        ui->inputFoodName->setFocus();
        return;
    }

    if (ui->comboCategory->currentIndex() < 0 || ui->comboUnit->currentIndex() < 0) {
        QMessageBox::warning(
            this,
            QStringLiteral("Input Required"),
            QStringLiteral("Please select a category and unit.")
        );
        return;
    }

    if (ui->spinQuantity->value() <= 0.0) {
        QMessageBox::warning(
            this,
            QStringLiteral("Invalid Quantity"),
            QStringLiteral("Quantity must be greater than zero.")
        );
        ui->spinQuantity->setFocus();
        return;
    }

    if (ui->dateExpiration->date() < ui->datePurchase->date()) {
        QMessageBox::warning(
            this,
            QStringLiteral("Invalid Date"),
            QStringLiteral("Expiration date cannot be earlier than purchase date.")
        );
        ui->dateExpiration->setFocus();
        return;
    }

    // Jika semua input valid, dialog berhasil diterima
    accept();
}

// Fungsi untuk mengambil data dari form
QString AddFoodDialog::getFoodName() const
{
    return ui->inputFoodName->text().trimmed();
}

QString AddFoodDialog::getCategory() const
{
    return ui->comboCategory->currentText();
}

double AddFoodDialog::getQuantity() const
{
    return ui->spinQuantity->value();
}

QString AddFoodDialog::getUnit() const
{
    return ui->comboUnit->currentText();
}

QDate AddFoodDialog::getPurchaseDate() const
{
    return ui->datePurchase->date();
}

QDate AddFoodDialog::getExpirationDate() const
{
    return ui->dateExpiration->date();
}

void AddFoodDialog::setFoodData(
    const QString &name,
    const QString &category,
    double quantity,
    const QString &unit,
    const QDate &expirationDate,
    const QDate &purchaseDate)
{
    ui->inputFoodName->setText(name);

    const QString cleanCategory = category.trimmed();
    if (!cleanCategory.isEmpty() && ui->comboCategory->findText(cleanCategory) < 0) {
        ui->comboCategory->addItem(cleanCategory);
    }
    ui->comboCategory->setCurrentText(cleanCategory);

    ui->spinQuantity->setValue(quantity);

    const QString cleanUnit = unit.trimmed();
    if (!cleanUnit.isEmpty() && ui->comboUnit->findText(cleanUnit) < 0) {
        ui->comboUnit->addItem(cleanUnit);
    }
    ui->comboUnit->setCurrentText(cleanUnit);

    if (purchaseDate.isValid()) {
        ui->datePurchase->setDate(purchaseDate);
    }
    if (expirationDate.isValid()) {
        ui->dateExpiration->setDate(expirationDate);
    }

    // Mengubah judul dan tombol untuk mode Edit
    setWindowTitle(QStringLiteral("Edit Food"));
    ui->lblDialogTitle->setText(QStringLiteral("Edit Food"));
    ui->lblDialogSubtitle->setText(QStringLiteral("Update your food inventory details."));
    ui->btnAddFood->setText(QStringLiteral("Save Changes"));
}

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QSqlQuery>
#include <QMessageBox>
#include <QFontDialog>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

/*
    9. Система управління нотатками.
    Передбачити створення, редагування та пошук нотаток із підтримкою тегів.
    Реалізувати збереження даних у SQLite та можливість резервного копіювання.
    Додати простий редактор тексту з форматуванням.
*/

MainWindow::~MainWindow()
{
    if (ui->pages->currentIndex() == 2)
        if (QMessageBox::question(this, "Confirmation", "Do you want to save the changes?") == QMessageBox::Yes)
            saveChanges();

    delete ui;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    db = QSqlDatabase::addDatabase("QSQLITE", "main");
    db.setDatabaseName("main.db");
    db.open();

    QSqlQuery query(db);
    query.exec("CREATE TABLE IF NOT EXISTS notes("
               "name TEXT NOT NULL,"
               "category TEXT,"
               "date TEXT NOT NULL,"
               "content TEXT,"
               "style TEXT, "
               "id INTEGER PRIMARY KEY AUTOINCREMENT)");
    model = new QSqlTableModel(this, db);
    model->setTable("notes");
    model->select();
    model->setEditStrategy(QSqlTableModel::OnManualSubmit);

    ui->table->setModel(model);
    ui->table->hideColumn(3);
    ui->table->hideColumn(4);
    ui->table->hideColumn(5);
    ui->table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->table->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->table->setAlternatingRowColors(true);

    changePage(0);
}

void MainWindow::on_exportButton_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Save File", QDir::homePath(), "JSON Files (*.json)");
    if (fileName.isEmpty()) return;

    QJsonArray array;

    for (int row = 0; row < model->rowCount(); ++row) {
        QJsonObject note;
        note["name"] = model->data(model->index(row, 0)).toString();
        note["category"] = model->data(model->index(row, 1)).toString();
        note["date"] = model->data(model->index(row, 2)).toString();
        note["content"] = model->data(model->index(row, 3)).toString();
        note["style"] = model->data(model->index(row, 4)).toString();
        note["id"] = model->data(model->index(row, 5)).toInt();
        array.append(note);
    }

    QJsonDocument doc(array);

    QFile file(fileName);
    if(!file.open(QIODevice::WriteOnly)) { QMessageBox::warning(this, "Error", "Cannot write to file."); return; }

    file.write(doc.toJson());
    file.close();
}

void MainWindow::on_importButton_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Open File", QDir::homePath(), "JSON Files (*.json)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) { QMessageBox::warning(this, "Error", "Cannot read from file."); return; }

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isArray()) { QMessageBox::warning(this, "Error", "Invalid JSON format."); return; }
    QJsonArray array = doc.array();

    model->removeRows(0, model->rowCount());

    for (const QJsonValue &value : array) {
        if (!value.isObject()) continue;

        QJsonObject note = value.toObject();
        int row = model->rowCount();
        model->insertRow(row);
        model->setData(model->index(row, 0), note["name"].toString());
        model->setData(model->index(row, 1), note["category"].toString());
        model->setData(model->index(row, 2), note["date"].toString());
        model->setData(model->index(row, 3), note["content"].toString());
        model->setData(model->index(row, 4), note["style"].toString());
        model->setData(model->index(row, 5), note["id"].toInt());
    }

    model->submitAll();
}

void MainWindow::on_noteStyleButton_clicked()
{
    QFontDialog dialog(this);
    dialog.setCurrentFont(ui->noteContentEdit->font());
    dialog.exec();

    ui->noteContentEdit->setFont(dialog.selectedFont());
}

void MainWindow::on_styleButton_clicked()
{
    QFontDialog dialog(this);
    dialog.setCurrentFont(ui->contentEdit->font());
    dialog.exec();

    ui->contentEdit->setFont(dialog.selectedFont());
}

void MainWindow::on_categoryFilter_textChanged(const QString &arg1)
{
    model->setFilter(QString("category LIKE '%1%'").arg(arg1));
    model->select();
}

void MainWindow::saveChanges()
{
    int row = ui->noteNameEdit->property("row").toInt();
    model->setData(model->index(row, 0), ui->noteNameEdit->text());
    model->setData(model->index(row, 1), ui->noteCategoryEdit->text());
    model->setData(model->index(row, 2), QDateTime::currentDateTime().toString("dd MMM yyyy, hh:mm"));
    model->setData(model->index(row, 3), ui->noteContentEdit->toPlainText());
    model->setData(model->index(row, 4), ui->noteContentEdit->font().toString());

    model->submitAll();
}

void MainWindow::on_noteDeleteButton_clicked()
{
    if (QMessageBox::question(this, "Confirmation", "Are you sure you want to delete the note?") != QMessageBox::Yes)
        return;

    int row = ui->noteNameEdit->property("row").toInt();
    model->removeRow(row);
    model->submitAll();

    changePage(0);
}

void MainWindow::on_noteSaveButton_clicked()
{
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("Confirmation");
    msgBox.setText("Do you want to save the changes?");
    msgBox.setIcon(QMessageBox::Question);
    QPushButton *saveButton = msgBox.addButton("Save", QMessageBox::AcceptRole);
    QPushButton *discardButton = msgBox.addButton("Discard", QMessageBox::DestructiveRole);
    QPushButton *cancelButton = msgBox.addButton("Cancel", QMessageBox::RejectRole);
    msgBox.exec();
    QAbstractButton* clicked = msgBox.clickedButton();
    if (clicked == saveButton) {
        saveChanges();

        changePage(0);
    } else if (clicked == discardButton && QMessageBox::question(this, "Confirmation", "Are you sure you want to discard the changes?") == QMessageBox::Yes)
        changePage(0);
}

void MainWindow::on_table_doubleClicked(const QModelIndex &index)
{
    if (!index.isValid()) return;

    ui->noteNameEdit->setProperty("row", index.row());
    changePage(2);

    ui->noteNameEdit->setText(model->data(model->index(index.row(), 0)).toString());
    ui->noteCategoryEdit->setText(model->data(model->index(index.row(), 1)).toString());
    ui->noteContentEdit->setText(model->data(model->index(index.row(), 3)).toString());
    QFont font;
    font.fromString(model->data(model->index(index.row(), 4)).toString());
    ui->noteContentEdit->setFont(font);
}

void MainWindow::on_addNoteButton_clicked()
{
    if (ui->nameEdit->text().isEmpty()) {
        ui->nameEdit->setPlaceholderText("Non-empty field");
        return;
    }

    int newRow = model->rowCount();
    model->insertRow(newRow);

    model->setData(model->index(newRow, 0), ui->nameEdit->text());
    model->setData(model->index(newRow, 1), ui->categoryEdit->text());
    model->setData(model->index(newRow, 2), QDateTime::currentDateTime().toString("dd MMM yyyy, hh:mm"));
    model->setData(model->index(newRow, 3), ui->contentEdit->toPlainText());
    model->setData(model->index(newRow, 4), ui->contentEdit->font().toString());

    model->submitAll();

    changePage(0);
}

void MainWindow::changePage(int page)
{
    switch (page) {
    case 0:
        ui->pages->setCurrentIndex(page);
        break;
    case 1:
        ui->nameEdit->clear();
        ui->nameEdit->setPlaceholderText("What title would you give?");
        ui->categoryEdit->clear();
        ui->contentEdit->clear();
        ui->contentEdit->setFont(QFont());

        ui->pages->setCurrentIndex(page);
        break;
    case 2:
        ui->noteNameEdit->clear();
        ui->noteCategoryEdit->clear();
        ui->noteContentEdit->clear();
        ui->noteContentEdit->setFont(QFont());

        ui->pages->setCurrentIndex(page);
        break;
    default: break;
    }
}

void MainWindow::on_newNoteButton_clicked()
{
    changePage(1);
}

void MainWindow::on_trashNoteButton_clicked()
{
    if (!ui->nameEdit->text().isEmpty() || !ui->contentEdit->toPlainText().isEmpty())
        if (QMessageBox::question(this, "Confirmation", "Do you want to discard the changes?") != QMessageBox::Yes)
            return;

    changePage(0);
}




























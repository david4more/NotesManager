#pragma once

#include <QMainWindow>
#include <QSqlTableModel>
#include <QDateTime>
#include <QSqlDatabase>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_trashNoteButton_clicked();

    void on_addNoteButton_clicked();

    void on_newNoteButton_clicked();

    void on_table_doubleClicked(const QModelIndex &index);

    void on_noteSaveButton_clicked();

    void on_noteDeleteButton_clicked();

    void on_categoryFilter_textChanged(const QString &arg1);

    void on_styleButton_clicked();

    void on_noteStyleButton_clicked();

    void on_exportButton_clicked();

    void on_importButton_clicked();

private:
    Ui::MainWindow *ui;
    QSqlTableModel* model;
    QSqlDatabase db;

    void changePage(int page);
    void saveChanges();
};

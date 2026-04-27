#ifndef SEARCHDIALOG_H
#define SEARCHDIALOG_H

#include <QDialog>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStackedWidget>
#include <QDialogButtonBox>
#include "search.h"

namespace Ui {
class SearchDialog;
}

class SearchDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SearchDialog(const std::string& databasePath, const std::string& xmlPath, QWidget *parent = nullptr);
    ~SearchDialog();

private slots:
    void on_searchButton_clicked();
    void on_resultList_itemDoubleClicked(QListWidgetItem *item);
    void on_pageUpButton_clicked();
    void on_pageDownButton_clicked();

private:
    Ui::SearchDialog *ui;
    search_module::Searcher* searcher;
    std::vector<search_module::SearchResult> searchResults;
    int currentPage;
    const int itemsPerPage = 10;
    
    void setupUI();
    void showResults(int page);
    void showDetailDialog(const search_module::SearchResult& result);
};

#endif // SEARCHDIALOG_H

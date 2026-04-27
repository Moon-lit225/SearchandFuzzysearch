#ifndef FUZZYSEARCHDIALOG_H
#define FUZZYSEARCHDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QChart>
#include <QChartView>
#include <QBarSeries>
#include <QBarSet>
#include <QCategoryAxis>
#include <QValueAxis>
#include "search.h"

namespace Ui {
class FuzzySearchDialog;
}

class FuzzySearchDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FuzzySearchDialog(const std::string& databasePath, const std::string& xmlPath, QWidget *parent = nullptr);
    ~FuzzySearchDialog();

private slots:
    void on_searchButton_clicked();
    void on_resultList_itemDoubleClicked(QListWidgetItem *item);
    void on_pageUpButton_clicked();
    void on_pageDownButton_clicked();

private:
    Ui::FuzzySearchDialog *ui;
    search_module::Searcher* searcher;
    std::vector<search_module::SearchResult> searchResults;
    std::string currentKeyword;
    int currentPage;
    const int itemsPerPage = 10;
    
    void setupUI();
    void showResults(int page);
    void showDetailDialog(const search_module::SearchResult& result);
    void updateYearChart();
};

#endif // FUZZYSEARCHDIALOG_H

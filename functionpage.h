#ifndef FUNCTIONPAGE_H
#define FUNCTIONPAGE_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class FunctionPage;
}
QT_END_NAMESPACE

class SearchDialog;
class FuzzySearchDialog;

class FunctionPage : public QWidget
{
    Q_OBJECT

public:
    explicit FunctionPage(const std::string& databasePath = "", const std::string& xmlPath = "", QWidget *parent = nullptr);
    ~FunctionPage();

 signals:
    void backToMain();

private slots:

    void on_pushButton_clicked();
    void on_pushButton_4_clicked();

private:
    Ui::FunctionPage *ui;
    std::string databasePath;
    std::string xmlPath;
};

#endif // FUNCTIONPAGE_H

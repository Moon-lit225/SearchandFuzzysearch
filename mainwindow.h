#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QProgressBar>
#include "XmlParser.h"
#include "FunctionPage.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // ########## �ؼ��޸ģ�ɾ����������Ĳۺ������� ##########
    // private slots:
    //     void onParseBtnClicked();
    //     void onParseStarted();
    //     void onParseFinished(bool success);
    //     void onParseMessage(const QString& msg);

private:
    XmlParser* m_parser;
    FunctionPage* m_functionPage; // ����ҳ��

    // UI组件
    QLineEdit* m_pathEdit;
    QPushButton* m_parseBtn;
    QPushButton* m_funcBtn;
    QTextEdit* m_logText;
    QProgressBar* m_progressBar;
    QLabel* m_statusLabel;
};

#endif // MAINWINDOW_H

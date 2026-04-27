#include "searchdialog.h" // 包含搜索对话框头文件
#include "ui_searchdialog.h" // 包含UI头文件
#include <QMessageBox> // 包含消息框头文件
#include <QDialog> // 包含对话框头文件
#include <QVBoxLayout> // 包含垂直布局头文件
#include <QTextEdit> // 包含文本编辑框头文件
#include "ui_fuzzysearchdialog.h" // 包含模糊搜索对话框UI头文件

// 构造函数，初始化对话框
SearchDialog::SearchDialog(const std::string& databasePath, const std::string& xmlPath, QWidget *parent) :
    QDialog(parent), // 调用父类构造函数
    ui(new Ui::SearchDialog), // 初始化UI对象
    searcher(new search_module::Searcher(databasePath, xmlPath)), // 初始化搜索器
    currentPage(0) // 初始页码为0
{
    ui->setupUi(this); // 设置UI
    setupUI(); // 自定义设置
}

// 析构函数，释放资源
SearchDialog::~SearchDialog()
{
    delete ui; // 释放UI对象
    delete searcher; // 释放搜索器
}

// 设置UI
void SearchDialog::setupUI() {
    // 初始化页面标签
    ui->pageLabel->setText("第 1 页");
    // 禁用翻页按钮
    ui->pageUpButton->setEnabled(false);
    ui->pageDownButton->setEnabled(false);
}

// 搜索按钮点击槽函数
void SearchDialog::on_searchButton_clicked() {
    QString searchText = ui->searchLineEdit->text().trimmed(); // 获取搜索文本并去除首尾空格
    if (searchText.isEmpty()) { // 检查文本是否为空
        QMessageBox::warning(this, "警告", "请输入搜索内容"); // 显示警告
        return;
    }
    
    std::string searchStr = searchText.toStdString(); // 转换为std::string
    int searchMode = ui->searchModeComboBox->currentIndex(); // 获取搜索模式
    
    // 执行搜索
    if (searchMode == 0) { // 按作者名搜索
        searchResults = searcher->searchByAuthor(searchStr);
    } else { // 按论文题目搜索
        searchResults = searcher->searchByTitle(searchStr);
    }
    
    // 显示搜索结果数量
    QMessageBox::information(this, "搜索结果", QString("找到 %1 篇论文").arg(searchResults.size()));
    
    // 计算哈希值并显示文件路径（仅用于调试）
    /*
    typedef unsigned long long DWORD64;
    DWORD64 ans = 0;
    for (int i = 0; i < searchStr.length(); i++) {
        ans = ((ans >> 8) & 0xf) ^ ((ans << 4) ^ searchStr[i]);
    }
    DWORD hash = ans & 0xfff;
    std::string filePath = searcher->getDatabasePath();
    if (searchMode == 0) {
        filePath += "\\author\\" + std::to_string(hash) + ".ini";
    } else {
        filePath += "\\article\\" + std::to_string(hash) + ".ini";
    }
    QMessageBox::information(this, "调试", QString("哈希值: %1\n文件路径: %2").arg(hash).arg(QString::fromStdString(filePath)));
    */
    
    // 获取详细信息
    for (auto& result : searchResults) {
        searcher->readPaperDetails(result);
    }
    
    // 显示结果
    currentPage = 0; // 重置页码
    showResults(currentPage); // 显示第一页
    
    // 更新翻页按钮状态
    ui->pageUpButton->setEnabled(false); // 第一页禁用上一页
    ui->pageDownButton->setEnabled(searchResults.size() > itemsPerPage); // 有更多结果时启用下一页
}

// 显示指定页码的结果
void SearchDialog::showResults(int page) {
    ui->resultList->clear(); // 清空结果列表
    
    int start = page * itemsPerPage; // 计算起始索引
    int end = std::min(start + itemsPerPage, (int)searchResults.size()); // 计算结束索引
    
    for (int i = start; i < end; i++) { // 遍历当前页的结果
        const search_module::SearchResult& result = searchResults[i]; // 获取当前结果
        // 构建显示文本：标题 + 年份
        QString itemText = QString("%1 (%2)").arg(QString::fromStdString(result.title)).arg(QString::fromStdString(result.year));
        QListWidgetItem* item = new QListWidgetItem(itemText); // 创建列表项
        item->setData(Qt::UserRole, i); // 存储索引
        ui->resultList->addItem(item); // 添加到列表
    }
    
    // 更新页面标签
    int totalPages = (searchResults.size() + itemsPerPage - 1) / itemsPerPage; // 计算总页数
    ui->pageLabel->setText(QString("第 %1 页，共 %2 页").arg(page + 1).arg(totalPages)); // 更新标签
    
    // 更新翻页按钮状态
    ui->pageUpButton->setEnabled(page > 0); // 非第一页启用上一页
    ui->pageDownButton->setEnabled(end < searchResults.size()); // 有更多结果时启用下一页
}

// 结果列表双击槽函数
void SearchDialog::on_resultList_itemDoubleClicked(QListWidgetItem *item) {
    int index = item->data(Qt::UserRole).toInt(); // 获取存储的索引
    if (index >= 0 && index < searchResults.size()) { // 检查索引是否有效
        showDetailDialog(searchResults[index]); // 显示详情
    }
}

// 显示论文详情弹窗
void SearchDialog::showDetailDialog(const search_module::SearchResult& result) {
    QDialog* detailDialog = new QDialog(this); // 创建对话框
    detailDialog->setWindowTitle("论文详情"); // 设置标题
    detailDialog->resize(600, 400); // 设置大小
    
    QVBoxLayout* layout = new QVBoxLayout(detailDialog); // 创建垂直布局
    
    QTextEdit* textEdit = new QTextEdit(detailDialog); // 创建文本编辑框
    textEdit->setReadOnly(true); // 设置为只读
    
    // 构建详情文本
    QString detailText;
    
    // 只显示有值的字段
    if (!result.title.empty()) {
        detailText += QString("标题: %1\n\n").arg(QString::fromStdString(result.title));
    }
    if (!result.authors.empty()) {
        detailText += QString("作者: %1\n\n").arg(QString::fromStdString(result.authors));
    }
    if (!result.year.empty()) {
        detailText += QString("年份: %1\n\n").arg(QString::fromStdString(result.year));
    }
    if (!result.venue.empty()) {
        detailText += QString("场所: %1\n\n").arg(QString::fromStdString(result.venue));
    }
    if (!result.journal.empty()) {
        detailText += QString("杂志: %1\n\n").arg(QString::fromStdString(result.journal));
    }
    if (!result.volume.empty()) {
        detailText += QString("卷号: %1\n\n").arg(QString::fromStdString(result.volume));
    }
    if (!result.number.empty()) {
        detailText += QString("期号: %1\n\n").arg(QString::fromStdString(result.number));
    }
    if (!result.pages.empty()) {
        detailText += QString("页码: %1\n\n").arg(QString::fromStdString(result.pages));
    }
    if (!result.doi.empty()) {
        detailText += QString("DOI: %1\n\n").arg(QString::fromStdString(result.doi));
    }
    
    textEdit->setText(detailText); // 设置文本
    layout->addWidget(textEdit); // 添加到布局
    
    QDialogButtonBox* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok, detailDialog); // 创建按钮盒
    layout->addWidget(buttonBox); // 添加到布局
    
    connect(buttonBox, &QDialogButtonBox::accepted, detailDialog, &QDialog::accept); // 连接信号槽
    
    detailDialog->exec(); // 显示对话框
    delete detailDialog; // 释放资源
}

// 上一页按钮点击槽函数
void SearchDialog::on_pageUpButton_clicked() {
    if (currentPage > 0) { // 检查是否可以上一页
        currentPage--; // 减少页码
        showResults(currentPage); // 显示上一页
    }
}

// 下一页按钮点击槽函数
void SearchDialog::on_pageDownButton_clicked() {
    int totalPages = (searchResults.size() + itemsPerPage - 1) / itemsPerPage; // 计算总页数
    if (currentPage < totalPages - 1) { // 检查是否可以下一页
        currentPage++; // 增加页码
        showResults(currentPage); // 显示下一页
    }
}

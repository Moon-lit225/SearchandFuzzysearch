#include "fuzzysearchdialog.h" // 包含模糊搜索对话框头文件
#include "ui_fuzzysearchdialog.h" // 包含UI头文件
#include <QMessageBox> // 包含消息框头文件
#include <QDialog> // 包含对话框头文件
#include <QVBoxLayout> // 包含垂直布局头文件
#include <QTextEdit> // 包含文本编辑框头文件
#include <QChart> // 包含图表头文件
#include <QChartView> // 包含图表视图头文件
#include <QBarSeries> // 包含柱状图系列头文件
#include <QBarSet> // 包含柱状图数据集头文件
#include <QCategoryAxis> // 包含分类轴头文件
#include <QValueAxis> // 包含数值轴头文件
#include <QVBoxLayout> // 包含垂直布局头文件
#include <QDialogButtonBox> // 包含对话框按钮盒头文件

// 构造函数，初始化对话框
FuzzySearchDialog::FuzzySearchDialog(const std::string& databasePath, const std::string& xmlPath, QWidget *parent) :
    QDialog(parent), // 调用父类构造函数
    ui(new Ui::FuzzySearchDialog), // 初始化UI对象
    searcher(new search_module::Searcher(databasePath, xmlPath)), // 初始化搜索器
    currentPage(0) // 初始页码为0
{
    ui->setupUi(this); // 设置UI
    setupUI(); // 自定义设置
}

// 析构函数，释放资源
FuzzySearchDialog::~FuzzySearchDialog()
{
    delete ui; // 释放UI对象
    delete searcher; // 释放搜索器
}

// 设置UI
void FuzzySearchDialog::setupUI() {
    // 初始化页面标签
    ui->pageLabel->setText("第 1 页");
    // 禁用翻页按钮
    ui->pageUpButton->setEnabled(false);
    ui->pageDownButton->setEnabled(false);
}

// 搜索按钮点击槽函数
void FuzzySearchDialog::on_searchButton_clicked() {
    QString keywordText = ui->keywordLineEdit->text().trimmed(); // 获取关键词并去除首尾空格
    if (keywordText.isEmpty()) { // 检查关键词是否为空
        QMessageBox::warning(this, "警告", "请输入关键词"); // 显示警告
        return;
    }

    currentKeyword = keywordText.toStdString(); // 保存当前关键词

    // 执行模糊搜索
    searchResults = searcher->fuzzySearch(currentKeyword);
    
    // 获取详细信息
    for (auto& result : searchResults) {
        searcher->readPaperDetails(result);
    }

    // 显示结果
    currentPage = 0; // 重置页码
    showResults(currentPage); // 显示第一页

    // 更新年份分布图表
    updateYearChart();

    // 更新翻页按钮状态
    ui->pageUpButton->setEnabled(false); // 第一页禁用上一页
    ui->pageDownButton->setEnabled(searchResults.size() > itemsPerPage); // 有更多结果时启用下一页
}

// 显示指定页码的结果
void FuzzySearchDialog::showResults(int page) {
    ui->resultList->clear(); // 清空结果列表

    int start = page * itemsPerPage; // 计算起始索引
    int end = std::min(start + itemsPerPage, (int)searchResults.size()); // 计算结束索引

    for (int i = start; i < end; i++) { // 遍历当前页的结果
        const search_module::SearchResult& result = searchResults[i]; // 获取当前结果
        QString title = QString::fromStdString(result.title); // 转换标题为QString
        QString highlightedTitle = searcher->highlightKeyword(title, QString::fromStdString(currentKeyword)); // 高亮关键词
        QString itemText = QString("%1 (%2)").arg(highlightedTitle).arg(QString::fromStdString(result.year)); // 构建显示文本
        QListWidgetItem* item = new QListWidgetItem; // 创建列表项
        item->setData(Qt::UserRole, i); // 存储索引
        item->setData(Qt::DisplayRole, itemText); // 设置显示文本
        ui->resultList->addItem(item); // 添加到列表
    }

    // 更新页面标签
    int totalPages = (searchResults.size() + itemsPerPage - 1) / itemsPerPage; // 计算总页数
    ui->pageLabel->setText(QString("第 %1 页，共 %2 页").arg(page + 1).arg(totalPages)); // 更新标签

    // 更新翻页按钮状态
    ui->pageUpButton->setEnabled(page > 0); // 非第一页启用上一页
    ui->pageDownButton->setEnabled(end < searchResults.size()); // 有更多结果时启用下一页
}

// 显示论文详情弹窗
void FuzzySearchDialog::showDetailDialog(const search_module::SearchResult& result) {
    QDialog* detailDialog = new QDialog(this); // 创建对话框
    detailDialog->setWindowTitle("论文详情"); // 设置标题
    detailDialog->resize(600, 400); // 设置大小

    QVBoxLayout* layout = new QVBoxLayout(detailDialog); // 创建垂直布局

    QTextEdit* textEdit = new QTextEdit(detailDialog); // 创建文本编辑框
    textEdit->setReadOnly(true); // 设置为只读

    QString title = QString::fromStdString(result.title); // 转换标题为QString
    QString highlightedTitle = searcher->highlightKeyword(title, QString::fromStdString(currentKeyword)); // 高亮关键词

    // 构建详情文本（HTML格式）
    QString detailText;
    
    // 只显示有值的字段
    if (!result.title.empty()) {
        detailText += QString("<h3>标题: %1</h3><br>")
                        .arg(highlightedTitle);
    }
    if (!result.authors.empty()) {
        detailText += QString("作者: %1<br><br>")
                        .arg(QString::fromStdString(result.authors));
    }
    if (!result.year.empty()) {
        detailText += QString("年份: %1<br><br>")
                        .arg(QString::fromStdString(result.year));
    }
    if (!result.venue.empty()) {
        detailText += QString("场所: %1<br><br>")
                        .arg(QString::fromStdString(result.venue));
    }
    if (!result.journal.empty()) {
        detailText += QString("杂志: %1<br><br>")
                        .arg(QString::fromStdString(result.journal));
    }
    if (!result.volume.empty()) {
        detailText += QString("卷号: %1<br><br>")
                        .arg(QString::fromStdString(result.volume));
    }
    if (!result.number.empty()) {
        detailText += QString("期号: %1<br><br>")
                        .arg(QString::fromStdString(result.number));
    }
    if (!result.pages.empty()) {
        detailText += QString("页码: %1<br><br>")
                        .arg(QString::fromStdString(result.pages));
    }
    if (!result.doi.empty()) {
        detailText += QString("DOI: %1<br><br>")
                        .arg(QString::fromStdString(result.doi));
    }

    textEdit->setHtml(detailText); // 设置HTML文本
    layout->addWidget(textEdit); // 添加到布局

    QDialogButtonBox* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok, detailDialog); // 创建按钮盒
    layout->addWidget(buttonBox); // 添加到布局

    connect(buttonBox, &QDialogButtonBox::accepted, detailDialog, &QDialog::accept); // 连接信号槽

    detailDialog->exec(); // 显示对话框
    delete detailDialog; // 释放资源
}

// 更新年份分布图表
void FuzzySearchDialog::updateYearChart() {
    // 清除旧的图表
    QLayout* oldLayout = ui->chartContainer->layout();
    if (oldLayout) {
        QLayoutItem* item;
        while ((item = oldLayout->takeAt(0)) != nullptr) {
            delete item->widget(); // 释放控件
            delete item; // 释放布局项
        }
        delete oldLayout; // 释放布局
    }

    // 获取年份分布
    std::vector<search_module::YearDistribution> distribution = searcher->getYearDistribution(searchResults);

    if (distribution.empty()) { // 无数据
        QVBoxLayout* layout = new QVBoxLayout(ui->chartContainer);
        QLabel* label = new QLabel("无数据", ui->chartContainer);
        label->setAlignment(Qt::AlignCenter);
        layout->addWidget(label);
        return;
    }

    // 创建柱状图
    QBarSeries* series = new QBarSeries(); // 创建柱状图系列
    QBarSet* set = new QBarSet("论文数量"); // 创建数据集合

    QStringList categories; // 存储年份标签
    for (const auto& yearDist : distribution) { // 遍历年份分布
        *set << yearDist.count; // 添加数据
        categories << QString::number(yearDist.year); // 添加年份标签
    }

    series->append(set); // 添加数据集合到系列

    QChart* chart = new QChart(); // 创建图表
    chart->addSeries(series); // 添加系列
    chart->setTitle("年份分布"); // 设置标题
    chart->setAnimationOptions(QChart::SeriesAnimations); // 设置动画

    QCategoryAxis* axisX = new QCategoryAxis(); // 创建X轴
    // 计算每个柱形的宽度，确保标签与柱形对齐
    int categoryCount = categories.size();
    for (int i = 0; i < categoryCount; ++i) { // 逐个添加分类
        // 设置分类位置为柱形中心
        axisX->append(categories[i], i);
    }
    axisX->setLabelsAngle(-45); // 设置标签角度
    axisX->setTickCount(categoryCount); // 设置刻度数量
    axisX->setRange(-0.5, categoryCount - 0.5); // 设置范围，使柱形居中显示
    axisX->setLabelsVisible(true); // 确保标签可见
    axisX->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue); // 设置标签位置
    chart->addAxis(axisX, Qt::AlignBottom); // 添加X轴
    series->attachAxis(axisX); // 关联系列与X轴
    
    // 调整图表边距，确保标签有足够空间显示
    chart->setMargins(QMargins(10, 10, 10, 50)); // 增加底部边距

    QValueAxis* axisY = new QValueAxis(); // 创建Y轴
    axisY->setLabelFormat("%d"); // 设置标签格式
    chart->addAxis(axisY, Qt::AlignLeft); // 添加Y轴
    series->attachAxis(axisY); // 关联系列与Y轴

    QChartView* chartView = new QChartView(chart); // 创建图表视图
    chartView->setRenderHint(QPainter::Antialiasing); // 设置抗锯齿

    QVBoxLayout* layout = new QVBoxLayout(ui->chartContainer); // 创建布局
    layout->addWidget(chartView); // 添加图表视图
}

// 结果列表双击槽函数
void FuzzySearchDialog::on_resultList_itemDoubleClicked(QListWidgetItem *item) {
    int index = item->data(Qt::UserRole).toInt(); // 获取存储的索引
    if (index >= 0 && index < searchResults.size()) { // 检查索引是否有效
        showDetailDialog(searchResults[index]); // 显示详情
    }
}

// 上一页按钮点击槽函数
void FuzzySearchDialog::on_pageUpButton_clicked() {
    if (currentPage > 0) { // 检查是否可以上一页
        currentPage--; // 减少页码
        showResults(currentPage); // 显示上一页
    }
}

// 下一页按钮点击槽函数
void FuzzySearchDialog::on_pageDownButton_clicked() {
    int totalPages = (searchResults.size() + itemsPerPage - 1) / itemsPerPage; // 计算总页数
    if (currentPage < totalPages - 1) { // 检查是否可以下一页
        currentPage++; // 增加页码
        showResults(currentPage); // 显示下一页
    }
}

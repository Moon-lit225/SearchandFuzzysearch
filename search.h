#pragma once
#include <string>
#include <vector>
#include <map>
#include <QString>
#include <QRegularExpression>

// 定义DWORD类型
typedef unsigned long DWORD;

namespace search_module {

// 搜索结果结构体，存储论文的基本信息
struct SearchResult {
    std::string title;       // 论文标题
    std::string authors;     // 作者列表
    std::string year;        // 发表年份
    std::string venue;       // 发表场所
    std::string journal;     // 发表杂志
    std::string volume;      // 卷号
    std::string number;      // 期号
    std::string pages;       // 页码
    std::string doi;         // DOI
    std::string flag;        // 标志位
    
    // 构造函数
    SearchResult() : title(""), authors(""), year(""), venue(""), journal(""), volume(""), number(""), pages(""), doi(""), flag("") {}
    SearchResult(const std::string& t, const std::string& a, const std::string& y, const std::string& v, const std::string& j, const std::string& vol, const std::string& num, const std::string& p, const std::string& d, const std::string& f)
        : title(t), authors(a), year(y), venue(v), journal(j), volume(vol), number(num), pages(p), doi(d), flag(f) {}
};

// 年份分布结构体
struct YearDistribution {
    int year;
    int count;

    YearDistribution(int y, int c) : year(y), count(c) {}
};

// 字符串匹配算法类
//
class StringMatcher {
public:
    // KMP算法，用于模式匹配
    //kmpSearch函数：
    //传参：text:待搜索的文本，pattern:要搜索的模式（如关键词）
    //返回值：返回一个整数向量，包含所有匹配的起始索引
    static std::vector<int> kmpSearch(const std::string& text, const std::string& pattern);
    // 生成next数组（KMP算法辅助）
    //computeNext函数：
    //传参：pattern:要搜索的模式（如关键词）
    //返回值:存储模式串的next数组
    //next数组储存了模式串中每个位置的最长公共前后缀长度，在匹配失败是，根据next数组快速
    //回溯模式串指针，避免重复比较
    static std::vector<int> computeNext(const std::string& pattern);
};

// 搜索器类
class Searcher {
public:
    // 构造函数
    Searcher(const std::string& databasePath, const std::string& xmlPath);

    // 按作者名搜索
    std::vector<SearchResult> searchByAuthor(const std::string& authorName);

    // 按论文题目搜索
    std::vector<SearchResult> searchByTitle(const std::string& title);

    // 模糊搜索（关键词搜索）
    std::vector<SearchResult> fuzzySearch(const std::string& keyword);

    // 获取年份分布，传入某一个SearchResult结构体向量的引用
    std::vector<YearDistribution> getYearDistribution(const std::vector<SearchResult>& results);

    // 高亮关键词
    //text:要处理的原始文本(标题或作者列表)
    //keyword:要高亮的关键词
    //返回值：返回一个被高亮标记的文本
    QString highlightKeyword(const QString& text, const QString& keyword);
    
    // 从XML文件中读取论文详细信息
    //result:要填充详细信息的SearchResult对象
    void readPaperDetails(SearchResult& result);
    
    // 获取数据库路径
    std::string getDatabasePath() const { return databasePath; }

private:
    std::string databasePath; // 数据库路径
    std::string xmlPath; // XML文件路径

    // 计算哈希值（与Data_initial中的Hash4函数保持一致）
    DWORD Hash4(const std::string& tar);

    // 从文件中读取数据，此时传入的参数为单个具体的哈希文件路径
    std::vector<std::string> readFromFile(const std::string& filePath);

    // 解析搜索结果，解析数据库文件中的每一行数据，将其转化为结构化的SearchResult结构体
    //line:数据库文件中的一行数据
    //返回值：返回一个SearchResult结构体
    SearchResult parseResult(const std::string& line);
    
    // 解析论文XML获取详细信息
    //xml:论文的XML字符串
    //result:要填充详细信息的SearchResult对象
    void parsePaperXml(const std::string& xml, SearchResult& result);
};

} // namespace search_module

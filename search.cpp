#include "search.h" // 包含搜索模块头文件
#include <fstream> // 包含文件流头文件
#include <sstream> // 包含字符串流头文件
#include <algorithm> // 包含算法头文件
#include <QString> // 包含QString头文件
#include <QRegularExpression> // 包含正则表达式头文件

//需要实现的函数：
//kmpSearch：返回匹配搜索文本的所有起始索引
//computeNext：计算KMP算法的next数组，用于快速回溯
//readFromFile：从文件中读取所有行，返回一个字符串向量
//parseResult：解析数据库文件中的每一行数据，将其转化为结构化的SearchResult结构体
//Hash4：计算字符串的哈希值，用于快速定位数据库文件中的相关行
//searchByAuthor：按作者名搜索论文，返回匹配的论文列表
//searchByTitle：按标题搜索论文，返回匹配的论文列表
//fuzzySearch：模糊搜索论文，返回匹配的论文列表
//getYearDistribution：获取所有论文的发表份分布，返回一个YearDistribution向量
//highlightKeyword：高亮显示关键词，返回一个字符串

namespace search_module { // 命名空间

// Searcher构造函数
Searcher::Searcher(const std::string& databasePath, const std::string& xmlPath) : databasePath(databasePath), xmlPath(xmlPath) {
}

// KMP算法实现，用于在文本中查找模式串的所有出现位置
//text:整个文本；pattern:要搜索的字符串（模式串）
std::vector<int> StringMatcher::kmpSearch(const std::string& text, const std::string& pattern) {
    std::vector<int> positions; // 存储匹配位置
    if (pattern.empty()) return positions; // 空模式串直接返回
    std::vector<int> next = computeNext(pattern); // 计算next数组
    int i = 0, j = 0; // i是文本指针，j是模式串指针
//文本指针不回退，一直往前走，若不匹配，j根据next数组回溯到前缀指针
    while (i < text.size()) { // 遍历文本
        if (j == -1 || text[i] == pattern[j]) { // 匹配成功或回溯到模式串开头
            i++; // 文本指针前进
            j++; // 模式串指针前进
            if (j == pattern.size()) { // 找到完整匹配
                positions.push_back(i - j); // 记录匹配位置
                j = next[j]; // 继续查找下一个匹配
            }
        } else { // 匹配失败，使用next数组回溯
            j = next[j]; // 模式串指针回溯
        }
    }
    return positions; // 返回匹配位置列表
}

// 计算KMP算法的next数组，用于快速回溯
//pattern:要搜索的字符串
std::vector<int> StringMatcher::computeNext(const std::string& pattern) {
    int n = pattern.size(); // 模式串长度
    std::vector<int> next(n + 1); // next数组
    next[0] = -1; // 初始值为-1
    int j = -1, i = 0; // j是前缀指针，i是后缀指针

    while (i < n) { // 遍历模式串
        if (j == -1 || pattern[i] == pattern[j]) { // 匹配成功
            i++; // 后缀指针前进
            j++; // 前缀指针前进
            next[i] = j; // 设置next值，利用已匹配的前缀信息，处理重叠匹配情况，保持算法高效性
        } else { // 匹配失败，回溯
            j = next[j]; // 前缀指针回溯
        }
    }
    return next; // 返回next数组
}

// 计算哈希值（与Data_initial中的Hash4函数保持一致）
DWORD Searcher::Hash4(const std::string& tar) {
    // 定义DWORD64类型
    typedef unsigned long long DWORD64;
    DWORD64 ans = 0; // 初始化哈希值
    for (int i = 0; i < tar.length(); i++) { // 遍历字符串每个字符
        ans = ((ans >> 8) & 0xf) ^ ((ans << 4) ^ tar[i]); // 哈希计算
    }
    return ans & 0xfff; // 返回12位哈希值
}

// 从某个哈希文件中读取数据，返回该哈希文件中的所有行
std::vector<std::string> Searcher::readFromFile(const std::string& filePath) {
    std::vector<std::string> lines; // 存储文件行
    std::ifstream file(filePath); // 打开文件
    if (file.is_open()) { // 文件打开成功
        std::string line; // 存储当前行
        while (std::getline(file, line)) { // 逐行读取
            lines.push_back(line); // 添加到结果中
        }
        file.close(); // 关闭文件
    }
    return lines; // 返回读取的行
}

// 解析搜索结果，将字符串转换为SearchResult结构体
SearchResult Searcher::parseResult(const std::string& line) {
    SearchResult result; // 初始化结果

    // 解析格式：title <-> flag 或 title$flag
    size_t pos = line.find(" <-> "); // 查找 <-> 分隔符
    if (pos != std::string::npos) { // 找到 <-> 分隔符
        result.title = line.substr(0, pos); // 提取标题
        result.flag = line.substr(pos + 5); // 提取标志
    } else if ((pos = line.find("$")) != std::string::npos) { // 找到 $ 分隔符
        result.title = line.substr(0, pos); // 提取标题
        result.flag = line.substr(pos + 1); // 提取标志
    }

    return result; // 返回解析结果
}

// 从XML文件中读取论文详细信息
void Searcher::readPaperDetails(SearchResult& result) {
    if (result.flag.empty()) return;

    try {
        // 确保xmlPath指向的是dblp.xml文件
        std::string fullXmlPath = xmlPath;
        // 移除路径末尾的反斜杠或斜杠
        while (!fullXmlPath.empty() && (fullXmlPath.back() == '\\' || fullXmlPath.back() == '/')) {
            fullXmlPath.pop_back();
        }
        // 检查路径是否已经包含dblp.xml
        size_t lastSlash = fullXmlPath.find_last_of("\\/");
        std::string fileName = lastSlash != std::string::npos ? fullXmlPath.substr(lastSlash + 1) : fullXmlPath;
        if (fileName != "dblp.xml") {
            fullXmlPath += "\\dblp.xml";
        }
        
        // 检查文件是否存在
        std::ifstream testFile(fullXmlPath);
        if (!testFile.good()) {
            return;
        }
        testFile.close();
        
        // flag是论文在XML文件中的偏移量
        long long offset = std::stoll(result.flag);

        // 打开原始XML文件
        std::ifstream xmlFile(fullXmlPath); // 以文本模式打开，让std::getline正确处理换行符

        if (xmlFile.is_open()) {
            // 移动到指定偏移量
            xmlFile.seekg(static_cast<std::streamoff>(offset));

            // 读取并解析XML片段
            std::string line;
            std::string paperXml;//存储目标文章的XML片段
            int tagCount = 0;//标签计数
            bool inPaper = false;//是否在文章标签内
            std::string paperTag; // 存储论文标签类型

            // 读取直到找到论文标签
            while (std::getline(xmlFile, line)) {
                // 检查是否是论文标签
                if ((line.find("<article") != std::string::npos) ||
                    (line.find("<inproceedings") != std::string::npos) ||
                    (line.find("<proceedings") != std::string::npos) ||
                    (line.find("<book") != std::string::npos) ||
                    (line.find("<incollection") != std::string::npos) ||
                    (line.find("<phdthesis") != std::string::npos) ||
                    (line.find("<mastersthesis") != std::string::npos) ||
                    (line.find("<www") != std::string::npos) ||
                    (line.find("<person") != std::string::npos) ||
                    (line.find("<data") != std::string::npos)) {
                    inPaper = true;//在文章内
                    tagCount = 1;//标签计数从1开始，因为当前行是起始标签
                    paperXml += line + "\n";//将当前行添加到XML片段中
                    
                    // 提取论文标签类型
                    size_t tagStart = line.find("<");
                    size_t tagEnd = line.find(">", tagStart);
                    if (tagStart != std::string::npos && tagEnd != std::string::npos) {
                        paperTag = line.substr(tagStart, tagEnd - tagStart + 1);
                    }
                    break;
                }
            }

            // 继续读取直到找到结束标签
            while (inPaper && std::getline(xmlFile, line)) {
                paperXml += line + "\n";

                // 统计标签
                // 统计开始标签数量
                size_t startTagPos = 0;
                int startTagCount = 0;
                //在line字符串中从startTagPos开始查找开始标签，将找到的位置赋值给startTagPos
                while ((startTagPos = line.find("<", startTagPos)) != std::string::npos) {
                // 检查<字符后面是否还有字符，确保<不是字符串的最后一个字符，再检查<字符下一个/
                    if (startTagPos + 1 < line.length() && line[startTagPos + 1] != '/') {
                        //判断该标签为开始标签
                        startTagCount++;//开始标签数++
                    }
                    startTagPos++;//下一次查找从同一行录的startTagPos开始
                }

                // 统计结束标签数量
                size_t endTagPos = 0;
                int endTagCount = 0;
                while ((endTagPos = line.find("</", endTagPos)) != std::string::npos) {
                    endTagCount++;
                    endTagPos += 2;
                }

                // 更新标签计数
                tagCount += startTagCount;
                tagCount -= endTagCount;

                // 检查是否完成
                if (tagCount == 0) {
                    break;
                }
            }

            // 如果没有找到结束标签，尝试另一种方法：查找与开始标签匹配的结束标签
            if (inPaper && tagCount != 0 && !paperTag.empty()) {
                // 提取标签名
                size_t tagNameStart = paperTag.find("<") + 1;
                size_t tagNameEnd = paperTag.find(">");
                if (tagNameStart < tagNameEnd) {
                    std::string tagName = paperTag.substr(tagNameStart, tagNameEnd - tagNameStart);
                    // 移除可能的属性
                    size_t spacePos = tagName.find(" ");
                    if (spacePos != std::string::npos) {
                        tagName = tagName.substr(0, spacePos);
                    }
                    // 构建结束标签
                    std::string endTag = "</" + tagName + ">";
                    // 查找结束标签
                    size_t endTagPos = paperXml.find(endTag);
                    if (endTagPos != std::string::npos) {
                        // 截取到结束标签
                        paperXml = paperXml.substr(0, endTagPos + endTag.length());
                    }
                }
            }

            xmlFile.close();

            // 解析XML获取详细信息
            // 这里使用简单的字符串匹配，实际项目中可以使用XML解析库
            parsePaperXml(paperXml, result);//将刚处理好的XML片段解析为详细信息
        }
    } catch (...) {
        // 忽略解析错误
    }
}

// 解析论文XML获取详细信息，传入参数为经过readPaperDetails处理后的目标XML片段
void Searcher::parsePaperXml(const std::string& xml, SearchResult& result) {
    // 解析标题
    size_t titleStart = xml.find("<title>");
    if (titleStart != std::string::npos) {
        size_t titleEnd = xml.find("</title>", titleStart);
        if (titleEnd != std::string::npos) {
            result.title = xml.substr(titleStart + 7, titleEnd - (titleStart + 7));
        }
    }

    // 解析作者
    size_t authorStart = xml.find("<author>");
    while (authorStart != std::string::npos) {
        size_t authorEnd = xml.find("</author>", authorStart);
        if (authorEnd != std::string::npos) {
            std::string author = xml.substr(authorStart + 8, authorEnd - (authorStart + 8));
            if (!result.authors.empty()) {
                result.authors += ", ";
            }
            result.authors += author;
            authorStart = xml.find("<author>", authorEnd);
        } else {
            break;
        }
    }

    // 解析年份
    size_t yearStart = xml.find("<year>");
    if (yearStart != std::string::npos) {
        size_t yearEnd = xml.find("</year>", yearStart);
        if (yearEnd != std::string::npos) {
            result.year = xml.substr(yearStart + 6, yearEnd - (yearStart + 6));
        }
    }

    // 解析月份
    size_t monthStart = xml.find("<month>");
    if (monthStart != std::string::npos) {
        size_t monthEnd = xml.find("</month>", monthStart);
        if (monthEnd != std::string::npos) {
            std::string month = xml.substr(monthStart + 7, monthEnd - (monthStart + 7));
            if (!result.year.empty()) {
                result.year = month + " " + result.year;
            }
        }
    }

    // 解析期刊或出版物
    size_t journalStart = xml.find("<journal>");
    if (journalStart != std::string::npos) {
        size_t journalEnd = xml.find("</journal>", journalStart);
        if (journalEnd != std::string::npos) {
            result.journal = xml.substr(journalStart + 9, journalEnd - (journalStart + 9));
        }
    }
    // 解析论文集标题
    if (result.journal.empty()) {
        size_t booktitleStart = xml.find("<booktitle>");
        if (booktitleStart != std::string::npos) {
            size_t booktitleEnd = xml.find("</booktitle>", booktitleStart);
            if (booktitleEnd != std::string::npos) {
                result.journal = xml.substr(booktitleStart + 11, booktitleEnd - (booktitleStart + 11));
            }
        }
    }
    // 解析会议标题
    if (result.journal.empty()) {
        size_t conferenceStart = xml.find("<conference>");
        if (conferenceStart != std::string::npos) {
            size_t conferenceEnd = xml.find("</conference>", conferenceStart);
            if (conferenceEnd != std::string::npos) {
                result.journal = xml.substr(conferenceStart + 12, conferenceEnd - (conferenceStart + 12));
            }
        }
    }
    // 解析会议录标题
    if (result.journal.empty()) {
        size_t proceedingsStart = xml.find("<proceedings>");
        if (proceedingsStart != std::string::npos) {
            size_t proceedingsEnd = xml.find("</proceedings>", proceedingsStart);
            if (proceedingsEnd != std::string::npos) {
                result.journal = xml.substr(proceedingsStart + 13, proceedingsEnd - (proceedingsStart + 13));
            }
        }
    }

    // 解析卷号
    size_t volumeStart = xml.find("<volume>");
    if (volumeStart != std::string::npos) {
        size_t volumeEnd = xml.find("</volume>", volumeStart);
        if (volumeEnd != std::string::npos) {
            result.volume = xml.substr(volumeStart + 8, volumeEnd - (volumeStart + 8));
        }
    }

    // 解析期号
    size_t numberStart = xml.find("<number>");
    if (numberStart != std::string::npos) {
        size_t numberEnd = xml.find("</number>", numberStart);
        if (numberEnd != std::string::npos) {
            result.number = xml.substr(numberStart + 8, numberEnd - (numberStart + 8));
        }
    }

    // 解析页码
    size_t pagesStart = xml.find("<pages>");
    if (pagesStart != std::string::npos) {
        size_t pagesEnd = xml.find("</pages>", pagesStart);
        if (pagesEnd != std::string::npos) {
            result.pages = xml.substr(pagesStart + 7, pagesEnd - (pagesStart + 7));
        }
    }

    // 解析DOI
    size_t eeStart = xml.find("<ee>");
    if (eeStart != std::string::npos) {
        size_t eeEnd = xml.find("</ee>", eeStart);
        if (eeEnd != std::string::npos) {
            std::string eeContent = xml.substr(eeStart + 4, eeEnd - (eeStart + 4));
            // 检查是否是DOI链接
            if (eeContent.find("doi.org") != std::string::npos) {
                // 提取DOI
                size_t doiPos = eeContent.find("/", eeContent.rfind("/") + 1);
                if (doiPos != std::string::npos) {
                    result.doi = eeContent.substr(doiPos + 1);
                } else {
                    result.doi = eeContent;
                }
            } else {
                result.doi = eeContent;
            }
        }
    }
}

// 按作者名搜索，返回匹配的论文列表
//先计算传入作者名的哈希值，根据哈希值定位到对应的作者文件，传参给readFromFile函数处理
//返回所有行的向量，后逐行调用parseResult函数解析，并将标题不为空的结果添加到results数组中
//返回results
std::vector<SearchResult> Searcher::searchByAuthor(const std::string& authorName) {
    std::vector<SearchResult> results; // 存储搜索结果

    // 计算作者名的哈希值
    DWORD hash = Hash4(authorName);
    std::string filePath = databasePath + "\\author\\" + std::to_string(hash) + ".ini"; // 构建文件路径

    // 读取文件内容
    std::vector<std::string> lines = readFromFile(filePath);

    // 解析结果
    for (const std::string& line : lines) { // 遍历文件行
        SearchResult result = parseResult(line); // 解析行
        if (!result.title.empty()) { // 确保标题不为空
            results.push_back(result); // 添加到结果中
        }
    }

    return results; // 返回搜索结果
}

// 按论文题目搜索，返回匹配的论文列表
std::vector<SearchResult> Searcher::searchByTitle(const std::string& title) {
    std::vector<SearchResult> results; // 存储搜索结果

    // 计算标题的哈希值
    DWORD hash = Hash4(title);
    std::string filePath = databasePath + "\\article\\" + std::to_string(hash) + ".ini"; // 构建文件路径

    // 读取文件内容
    std::vector<std::string> lines = readFromFile(filePath);

    // 解析结果
    for (const std::string& line : lines) { // 遍历文件行
        SearchResult result = parseResult(line); // 解析行
        // 进行精确匹配
        if (!result.title.empty() && result.title == title) { // 确保标题不为空且与搜索标题匹配
            results.push_back(result); // 添加到结果中
        }
    }
    return results; // 返回搜索结果
}

// 模糊搜索（关键词搜索），返回匹配的论文列表
std::vector<SearchResult> Searcher::fuzzySearch(const std::string& keyword) {
    std::vector<SearchResult> results; // 存储搜索结果

    // 遍历所有文章文件
    for (int i = 0; i < 4096; i++) { // MAX_NUM = 4096
        std::string filePath = databasePath + "\\article\\" + std::to_string(i) + ".ini"; // 构建文件路径
        std::vector<std::string> lines = readFromFile(filePath); // 读取文件内容

        for (const std::string& line : lines) { // 遍历文件行
            SearchResult result = parseResult(line); // 解析行
            if (!result.title.empty()) { // 确保标题不为空
                // 使用KMP算法进行模式匹配
                std::vector<int> positions = StringMatcher::kmpSearch(result.title, keyword);
                if (!positions.empty()) { // 找到匹配
                    results.push_back(result); // 添加到结果中
                }
            }
        }
    }

    return results; // 返回搜索结果
}

// 获取年份分布，返回每年的论文数量
std::vector<YearDistribution> Searcher::getYearDistribution(const std::vector<SearchResult>& results) {
    std::map<int, int> yearCount; // 存储每年的论文数量

    // 统计每个年份的文章数量
    for (const SearchResult& result : results) { // 遍历搜索结果
        if (!result.year.empty()) { // 确保年份不为空
            try {
                int year = std::stoi(result.year); // 转换年份为整数
                yearCount[year]++; // 增加计数
            } catch (...) {
                // 忽略无效年份
            }
        }
    }

    // 转换为YearDistribution向量
    std::vector<YearDistribution> distribution; // 存储年份分布
    for (const auto& pair : yearCount) { // 遍历年份计数
        distribution.emplace_back(pair.first, pair.second); // 创建YearDistribution对象
    }

    // 按年份排序
    std::sort(distribution.begin(), distribution.end(), [](const YearDistribution& a, const YearDistribution& b) {
        return a.year < b.year; // 按年份升序排序
    });

    return distribution; // 返回年份分布
}

// 高亮关键词，返回带高亮标记的文本
QString Searcher::highlightKeyword(const QString& text, const QString& keyword) {
    if (keyword.isEmpty()) return text; // 空关键词直接返回原文本

    QString highlighted = text; // 初始化结果
    QRegularExpression regex(keyword, QRegularExpression::CaseInsensitiveOption); // 创建正则表达式
    QRegularExpressionMatchIterator it = regex.globalMatch(highlighted); // 查找所有匹配

    int offset = 0; // 偏移量，用于处理替换后的位置变化
    while (it.hasNext()) { // 遍历所有匹配
        QRegularExpressionMatch match = it.next(); // 获取匹配
        int pos = match.capturedStart() + offset; // 计算实际位置
        int length = match.capturedLength(); // 匹配长度
        QString matchText = match.captured(); // 匹配文本
        QString replacement = QString("<font color=\"#FF0000\">%1</font>").arg(matchText); // 构建替换文本
        highlighted.replace(pos, length, replacement); // 替换文本
        offset += replacement.length() - length; // 更新偏移量
    }

    return highlighted; // 返回带高亮的文本
}

} // namespace search_module

#define Data_initial_EXPORTS // 定义DLL导出宏
#include "Data_initial.h" // 包含头文件
//#define DEBUGING // 调试模式开关（注释掉表示关闭调试）

namespace data_initial { // 数据初始化命名空间
const int MAX_NUM = 4096; // HASH最大值(修改需同步Hash4函数)
std::atomic<long long> total_num(0); // 初始化总记录数（原子操作保证线程安全）
int alive_thread_initial = 0; // 存活的读取线程数量
bool sys_writing = false; // 系统写入状态标志
//sys_writing标志用于避免读写冲突，保证写入操作时读取线程不会修改链表数据
bool outtmpwzfl[MAX_NUM] = { false }; // 文章数据写入标志数组
bool outtmpzzfl[MAX_NUM] = { false }; // 作者数据写入标志数组
bool outtmpyearfl[3000] = { false }; // 年份数据写入标志数组
out_string* outtmpwz[MAX_NUM] = { 0 }; // 文章数据链表头指针数组
out_string* outtmpzz[MAX_NUM] = { 0 }; // 作者数据链表头指针数组
out_string* outtmpyear[3000] = { 0 }; // 年份数据链表头指针数组
vector<string> auth[16]; // 作者数据临时存储数组（按线程ID分组）
string quike_reader[16]; // 快速读取缓冲区（按线程ID分组）
DWORD quike_reader_p[16] = { 0 }; // 快速读取缓冲区指针位置（按线程ID分组）

class out_string { // 输出数据存储类（链表结构）
public:
    string out; // 存储输出字符串
    out_string* next; // 指向下一个节点的指针
    out_string() { // 构造函数
        out = ""; // 初始化输出字符串为空
        next = NULL; // 初始化下一个指针为空
    }
};

template<typename T> inline void sort(vector<T>& a, int s, int t) { // 快速排序模板函数
    if (s >= t)return; // 递归终止条件：起始位置大于等于结束位置
    int l = s, r = t; // 初始化左右指针
    T tmp = a[s]; // 选择基准元素
    while (l < r) { // 分区过程
        while (l < r && a[r] >= tmp)r--; // 从右向左找小于基准的元素
        while (l < r && a[l] <= tmp)l++; // 从左向右找大于基准的元素
        if (l != r)swap(a[r], a[l]); // 交换左右指针指向的元素
    }
    swap(a[s], a[r]); // 将基准元素放到正确位置
    sort(a, s, l - 1); // 递归排序左半部分
    sort(a, l + 1, t); // 递归排序右半部分
    return;
}

inline void push_wz(string content, DWORD num) { // 推送文章数据到链表
    //如果sys_writing为true，说明当前正在写入数据，需要等待写入完成
    while (sys_writing) { Sleep(1000); } // 等待系统写入完成
    while (outtmpwzfl[num]) {} // 等待该哈希槽可用（自旋锁）
    outtmpwzfl[num] = true; // 设置标志位为占用状态
    out_string* tmp = outtmpwz[num]; // 保存当前链表头
    outtmpwz[num] = new out_string; // 创建新节点
    outtmpwz[num]->out = content; // 设置新节点内容
    outtmpwz[num]->next = tmp; // 新节点指向原链表头
    outtmpwzfl[num] = false; // 释放标志位
    return;
}

inline void push_year(string content, DWORD num) { // 推送年份数据到链表
    while (sys_writing) { Sleep(1000); } // 等待系统写入完成
    while (outtmpyearfl[num]) {} // 等待该年份槽可用（自旋锁）
    outtmpyearfl[num] = true; // 设置标志位为占用状态
    out_string* tmp = outtmpyear[num]; // 保存当前链表头
    outtmpyear[num] = new out_string; // 创建新节点
    outtmpyear[num]->out = content; // 设置新节点内容
    outtmpyear[num]->next = tmp; // 新节点指向原链表头
    outtmpyearfl[num] = false; // 释放标志位
    return;
}

inline void push_author(string content, DWORD num) { // 推送作者数据到链表
    while (sys_writing) { Sleep(1000); } // 等待系统写入完成，写入完成后，继续将数据存入链表中
    while (outtmpzzfl[num]) {} // 等待该哈希槽可用（自旋锁）
    outtmpzzfl[num] = true; // 设置标志位为占用状态
    out_string* tmp = outtmpzz[num]; // 保存当前链表头
    outtmpzz[num] = new out_string; // 创建新节点
    outtmpzz[num]->out = content; // 设置新节点内容
    outtmpzz[num]->next = tmp; // 新节点指向原链表头
    outtmpzzfl[num] = false; // 释放标志位
    return;
}

inline DWORD Hash4(const string& tar) { // 12位字符串哈希函数
    DWORD64 ans = 0; // 初始化哈希值
    for (int i = 0; i < tar.length(); i++) { // 遍历字符串每个字符
        ans = ((ans >> 8) & 0xf) ^ ((ans << 4) ^ tar[i]); // 哈希计算：右移8位与左移4位异或
    }
    return ans & 0xfff; // 返回12位哈希值（0-4095）
}

inline bool gotchar(fstream& iner, DWORD ID, char& outs) { // 从文件中获取字符（带缓冲区）
    if (quike_reader[ID] == "" || quike_reader_p[ID] >= quike_reader[ID].size()) { // 检查缓冲区是否为空或已读完
        if (getline(iner, quike_reader[ID])) // 读取新的一行到缓冲区
            quike_reader_p[ID] = 0; // 重置缓冲区指针
        else return false; // 文件读取失败
    }
    outs = quike_reader[ID][quike_reader_p[ID]]; // 从缓冲区获取字符
    quike_reader_p[ID]++; // 移动缓冲区指针
    return true; // 成功获取字符
}

inline void Create_article(string name, DWORD flag, vector<string>& author, DWORD years, DWORD ID) { // 创建文章记录
    if (author.size() > 256) { // 作者数量异常处理（超过256个作者）
        DWORD nh = Hash4(name); // 计算文章名称的哈希值
        push_wz(name + " <-> " + to_string(flag), nh); // 推送文章数据
        push_year(name, years); // 推送年份数据
        total_num++; // 增加总记录数
        return;
    }
    for (int i = 0; i < author.size(); i++)auth[ID].push_back(author[i]); // 将作者添加到临时存储
    DWORD nh = Hash4(name); // 计算文章名称的哈希值
    push_wz(name + " <-> " + to_string(flag), nh); // 推送文章数据
    push_year(name, years); // 推送年份数据
    // 修复原push_author参数错误（原代码传author向量，现按Hash后值传）
    for (auto& a : author) { // 遍历所有作者
        push_author(name + "$" + to_string(flag), Hash4(a)); // 推送作者数据（文章名$标志位）
    }
    author.clear(); // 清空作者向量
    total_num++; // 增加总记录数
    return;
}

inline DWORD Write_Record(fstream& iner, DWORD flag, string& tar, DWORD ID) { // 写入记录函数（解析XML标签）
    if (tar.find("<article") == string::npos && tar.find("<inproceedings") == string::npos && tar.find("<proceedings") == string::npos &&
        tar.find("<book") == string::npos && tar.find("<incollection") == string::npos && tar.find("<phdthesis") == string::npos &&
        tar.find("<mastersthesis") == string::npos && tar.find("<www") == string::npos && tar.find("<person") == string::npos &&
        tar.find("<data") == string::npos) // 查找起始标签（检查是否为有效记录类型）
        return 0; // 不是有效记录类型，返回0
    char tmpc; // 临时字符变量
    string tmp; // 临时字符串变量
    int kd = 0; // 标签嵌套深度计数器
    vector<string> author; // 作者向量
    string name = ""; // 文章名称
    author.clear(); // 清空作者向量
    DWORD err_protection = 0; // 数据格式异常保护（记录错误位置）
    while (gotchar(iner, ID, tmpc)) { // 循环读取字符
        if (tmpc == '<') { // 遇到开始标签
            tmp = "<"; // 初始化临时字符串
            if (kd == 0) {
                err_protection = (DWORD)(iner.tellg()) + quike_reader_p[ID] - quike_reader[ID].length(); // 记录错误保护位置
            }
            kd++; // 增加嵌套深度
            continue; // 继续循环
        }
        else if (tmpc == '>' && kd > 0) { // 遇到结束标签
            kd--; // 减少嵌套深度
            tmp = tmp + '>'; // 添加到临时字符串
            if (tmp == "<author>" || tmp == "<editor>") { // 作者标签
                tmp = ""; // 清空临时字符串
                while (gotchar(iner, ID, tmpc)) { // 读取作者名称
                    if (tmpc != '<')tmp = tmp + tmpc; // 非标签字符添加到临时字符串
                    else {
                        author.push_back(tmp); // 将作者添加到向量
                        break; // 遇到新标签，结束读取
                    }
                }
            }
            else if (tmp == "<title>" || tmp == "<booktitle>") { // 标题标签
                tmp = ""; // 清空临时字符串
                while (gotchar(iner, ID, tmpc)) { // 读取标题内容
                    if (tmpc != '<')tmp = tmp + tmpc; // 非标签字符添加到临时字符串
                    else {
                        name = tmp; // 设置文章名称
                        break; // 遇到新标签，结束读取
                    }
                }
            }
            else if (tmp == "<year>") { // 年份标签（完成记录需要数据的提取）
                int years = 0; // 年份变量
                while (gotchar(iner, ID, tmpc)) { // 跳过空格
                    if (tmpc != ' ')break; // 遇到非空格字符结束循环
                }
                while (tmpc >= '0' && tmpc <= '9') { // 读取数字年份
                    years = years * 10 + tmpc - '0'; // 计算年份值
                    gotchar(iner, ID, tmpc); // 读取下一个字符
                }
                Create_article(name, flag, author, years, ID); // 创建文章记录
                break; // 记录处理完成，退出循环
            }
            if (kd <= 0) { // 标签完全闭合
                kd = 0; // 重置深度计数器
            }
        }
        else if (kd > 0) { // 标签内部内容
            tmp = tmp + tmpc; // 添加到临时字符串
        }
    }
    return 0; // 正常返回
}

void reader(fstream& iner, DWORD offset, DWORD Terminal, DWORD ID) { // 数据读取子线程函数
#ifdef DEBUGING
    cout << "线程" << ID << "开始读取" << endl; // 调试信息：线程开始读取
#endif
    iner.seekg(offset); // 设置文件读取位置
    char tmpc; // 临时字符变量
    string tmp; // 临时字符串变量
    DWORD flag = 0; // 当前偏移量（记录标签开始位置）
    DWORD position = (DWORD)(iner.tellg()) + quike_reader_p[ID] - quike_reader[ID].length(); // 计算当前位置

    while (position <= Terminal + 1) { // 循环读取直到终点位置
        // 重置临时变量
        tmp.clear();
        flag = 0;

        // 跳过空白字符，找到下一个开始标签
        while (gotchar(iner, ID, tmpc)) {
            if (tmpc == '<') {
                tmp = "<"; // 开始构建标签
                flag = (DWORD)(iner.tellg()) + quike_reader_p[ID] - quike_reader[ID].length(); // 记录标签开始位置
                break;
            }
        }

        if (flag == 0) break; // 没有找到开始标签，结束循环

        // 读取标签内容直到遇到>
        while (gotchar(iner, ID, tmpc)) {
            tmp = tmp + tmpc;
            if (tmpc == '>') {
                break; // 标签结束
            }
        }

        // 检查是否是有效记录类型
        if (tmp.find("<article") != string::npos || tmp.find("<inproceedings") != string::npos ||
            tmp.find("<proceedings") != string::npos || tmp.find("<book") != string::npos ||
            tmp.find("<incollection") != string::npos || tmp.find("<phdthesis") != string::npos ||
            tmp.find("<mastersthesis") != string::npos || tmp.find("<www") != string::npos ||
            tmp.find("<person") != string::npos || tmp.find("<data") != string::npos) {

            // 调用Write_Record处理
            while (flag) {
                flag = Write_Record(iner, flag, tmp, ID); // 异常数据重试
            }
        }

        // 更新当前位置
        position = (DWORD)(iner.tellg()) + quike_reader_p[ID] - quike_reader[ID].length();
    }
    //调用一次reader处理一个子线程，一次调用完后减少一个活线程
    alive_thread_initial--; // 减少存活线程计数
#ifdef DEBUGING
    cout << "线程" << ID << "读取完成" << endl; // 调试信息：线程读取完成
#endif
    return;
}

string _FileUrl_All; // 全局文件路径变量

inline void do_writer() { // 文件写入逻辑函数
    // 确保目录存在（QT下兼容路径）
    _mkdir((_FileUrl_All + "database\\article").c_str()); // 创建文章数据目录
    _mkdir((_FileUrl_All + "database\\author").c_str()); // 创建作者数据目录
    _mkdir((_FileUrl_All + "database\\year").c_str()); // 创建年份数据目录

    for (int i = 0; i < MAX_NUM; i++) { // 遍历所有文章哈希槽
        if (outtmpwz[i] == NULL)continue; // 跳过空槽
        fstream ot(_FileUrl_All + "database\\article\\" + to_string(i) + ".ini", ios::app); // 打开文章数据文件
        out_string* now = outtmpwz[i]; // 获取链表头
        outtmpwz[i] = NULL; // 清空链表头指针
        while (now != NULL) { // 遍历链表
            ot << (now->out) << endl; // 写入数据到文件
            out_string* tmp = now; // 保存当前节点
            now = now->next; // 移动到下一个节点
            delete tmp; // 删除当前节点
        }
        ot.close(); // 关闭文件
    }
    for (int i = 0; i < MAX_NUM; i++) { // 遍历所有作者哈希槽
        if (outtmpzz[i] == NULL)continue; // 跳过空槽
        fstream ot(_FileUrl_All + "database\\author\\" + to_string(i) + ".ini", ios::app); // 打开作者数据文件
        out_string* now = outtmpzz[i]; // 获取链表头
        outtmpzz[i] = NULL; // 清空链表头指针
        while (now != NULL) { // 遍历链表
            ot << (now->out) << endl; // 写入数据到文件
            out_string* tmp = now; // 保存当前节点
            now = now->next; // 移动到下一个节点
            delete tmp; // 删除当前节点
        }
        ot.close(); // 关闭文件
    }
    for (int i = 0; i < 3000; i++) { // 遍历所有年份槽
        if (outtmpyear[i] == NULL)continue; // 跳过空槽
        fstream ot(_FileUrl_All + "database\\year\\" + to_string(i) + ".ini", ios::app); // 打开年份数据文件
        out_string* now = outtmpyear[i]; // 获取链表头
        outtmpyear[i] = NULL; // 清空链表头指针
        while (now != NULL) { // 遍历链表
            ot << (now->out) << endl; // 写入数据到文件
            out_string* tmp = now; // 保存当前节点
            now = now->next; // 移动到下一个节点
            delete tmp; // 删除当前节点
        }
        ot.close(); // 关闭文件
    }

    for (int i = 1; i < 16; i++) { // 合并各线程的作者数据到主线程
        for (int j = 0; j < auth[i].size(); j++) { // 遍历每个线程的作者列表
            auth[0].push_back(auth[i][j]); // 将作者添加到主线程列表
        }
        auth[i].clear(); // 清空该线程的作者列表
    }
    fstream allauthor(_FileUrl_All + "database\\author_rank", ios::app); // 打开作者排名文件
    sort(auth[0], 0, (int)auth[0].size() - 1); // 对作者列表进行排序
    if (!auth[0].empty()) { // 检查作者列表是否为空
        string tmpau = auth[0][0]; // 初始化当前作者
        int tot = 0; // 初始化计数器
        for (int i = 0; i < auth[0].size(); i++) { // 遍历所有作者
            if (auth[0][i] != tmpau) { // 遇到新作者
                allauthor << tot << " " << tmpau << endl; // 写入前一个作者的统计
                tmpau = auth[0][i]; // 更新当前作者
                tot = 1; // 重置计数器
            }
            else { // 相同作者
                tot++; // 增加计数器
            }
        }
        // 写入最后一个作者的统计
        allauthor << tot << " " << tmpau << endl;
    }
    allauthor.close(); // 关闭作者排名文件
    auth[0].clear(); // 清空主线程作者列表
}
//writing_finished标志用于通知写入线程所有读取线程已完成，触发最后的写入操作
bool writing_finished = false; // 写入完成标志

void writer() { // 数据写入子线程函数
    int mytmp = 0; // 临时记录数
    while (!writing_finished) { // 循环直到写入完成标志为真
        if (total_num - mytmp >= 1000000) { // 检查是否需要批量写入（每100万条记录）
#ifdef DEBUGING//调试状态下输出信息
            cout << "写入线程开始批量写入." << endl; // 调试信息：开始批量写入
#endif
            sys_writing = true; // 设置系统写入状态
            mytmp = (int)total_num; // 更新临时记录数
            do_writer(); // 执行写入操作
            sys_writing = false; // 写入完成后，清除系统写入状态
        }
#ifdef DEBUGING
        cout << "写入线程等待中" << endl; // 调试信息：写入线程等待
        Sleep(3000); // 调试模式下等待3秒
#else
        Sleep(500); // 正常模式下等待0.5秒
#endif
    }
#ifdef DEBUGING
    cout << "写入线程开始收尾." << endl; // 调试信息：开始收尾写入
#endif
    sys_writing = true; // 设置系统写入状态
    mytmp = (int)total_num; // 更新临时记录数
    do_writer(); // 执行最后一次写入操作
    sys_writing = false; // 清除系统写入状态
#ifdef DEBUGING
    cout << "写入线程完成." << endl; // 调试信息：写入线程完成
#endif
    return;
}
//这里不太理解
inline LPCWSTR stringtolstr(string str) { // 字符串转换为宽字符串函数
    // QT下兼容字符转换（修复原内存泄漏）
    int len = MultiByteToWideChar(CP_ACP, 0, str.c_str(), -1, NULL, 0); // 计算所需缓冲区大小
    wchar_t* ans = new wchar_t[len]; // 分配宽字符缓冲区
    MultiByteToWideChar(CP_ACP, 0, str.c_str(), -1, ans, len); // 执行字符转换
    return ans; // 返回宽字符串指针
}
//Max_thread 最大线程数
//TOTAL_THREAD 系统允许同时运行的总线程数
//File_check 是否检查database/finish.db数据库是否存在
//_FileUrl 文件路径，指向XML文件所在的目录路径
//返回值 是否成功
//两个CreateFile函数，一个用于检查数据库是否存在，一个用于获取XML文件大小
bool initial_readers(DWORD Max_thread, DWORD TOTAL_THREAD, bool File_check, char* _FileUrl) { // 多线程读取文件初始化函数
    _FileUrl_All = (string)_FileUrl; // 设置全局文件路径
    // 修复路径拼接（QT下兼容Windows路径）
    string finishDbPath = _FileUrl_All + "database\\finish.db"; // 完成标记文件路径
    HANDLE check_file_handle = CreateFile( // 创建文件句柄检查数据库是否已存在
        stringtolstr(finishDbPath), // 文件路径（转换为宽字符串）
        FILE_READ_EA, // 文件访问模式：读取扩展属性
        FILE_SHARE_READ, // 共享模式：允许其他进程读取
        NULL, // 安全属性
        OPEN_EXISTING, // 创建方式：打开已存在文件
        FILE_ATTRIBUTE_NORMAL, // 文件属性：普通
        NULL // 模板文件：无
        );
    if (File_check && check_file_handle != INVALID_HANDLE_VALUE) { // 检查文件存在且需要检查
        cout << "已存在生成的数据库，直接返回" << endl; // 输出提示信息
        CloseHandle(check_file_handle); // 关闭文件句柄
        return true; // 返回成功
    }
    CloseHandle(check_file_handle); // 关闭文件句柄

    if (Max_thread > 16) { // 检查线程数是否超过限制
        cout << "最大线程数不能超过16" << endl; // 输出错误信息
        return false; // 返回失败
    }
    alive_thread_initial = 0; // 初始化存活线程计数

    // 创建目录（QT下兼容system命令）
    string paths = "mkdir \"" + _FileUrl_All + "database\\author\" 2>nul"; // 创建作者目录命令
    //2>nul用于抑制命令执行时的错误信息，若输入目录不存在，命令会创建目录，若存在命令会返回错误，但错误信息被重定向到nul
    //故控制台不会显示错误信息
    system(paths.c_str()); // 执行系统命令
#ifdef DEBUGING
    cout << paths << endl; // 调试信息：输出命令
#endif
    paths = "mkdir \"" + _FileUrl_All + "database\\article\" 2>nul"; // 创建文章目录命令
    system(paths.c_str()); // 执行系统命令
#ifdef DEBUGING
    cout << paths << endl; // 调试信息：输出命令
#endif
    paths = "mkdir \"" + _FileUrl_All + "database\\year\" 2>nul"; // 创建年份目录命令
    system(paths.c_str()); // 执行系统命令
#ifdef DEBUGING
    cout << paths << endl; // 调试信息：输出命令
#endif

    thread* readers[16] = { nullptr }; // 读取线程指针数组
    fstream* infile = new fstream[Max_thread]; // 文件流数组
    string xmlPath = _FileUrl_All + "dblp.xml"; // XML文件路径
    for (int i = 0; i < Max_thread; i++) { // 打开所有文件流
        infile[i].open(xmlPath, ios::in); // 打开XML文件
        if (!infile[i]) { // 检查文件是否成功打开
            cout << "文件" << i << "无法打开：" << xmlPath << endl; // 输出错误信息
            return false; // 返回失败
        }
    }

    // 获取文件大小（QT下兼容）
    DWORD64 filesize = 0; // 文件大小变量
    HANDLE target_file_handle = CreateFile( // 创建文件句柄获取文件大小
        stringtolstr(xmlPath), // 转换为宽字符串
        GENERIC_READ, // 文件访问模式：读取
        FILE_SHARE_READ, // 共享模式：允许读取
        NULL, // 安全属性
        OPEN_EXISTING, // 创建方式：打开已存在文件
        FILE_ATTRIBUTE_NORMAL, // 文件属性：普通
        NULL // 模板文件句柄
        );
    if (target_file_handle != INVALID_HANDLE_VALUE) { // 检查文件句柄是否有效
        filesize = GetFileSize(target_file_handle, NULL); // 获取文件大小
        CloseHandle(target_file_handle); // 关闭文件句柄
    }
#ifdef DEBUGING
    cout << "文件大小:" << filesize << endl; // 调试信息：输出文件大小
#endif

    DWORD64 offset = filesize / Max_thread; // 计算每个线程的读取偏移量
#ifdef DEBUGING
    cout << "开始创建读取线程" << endl; // 调试信息：开始创建读取线程
#endif

    // 创建写入线程（QT下thread传参兼容）
    //thread：C++标准库中的线程类，用于创建和管理线程
    //writer：创建的线程对象名
    //(writer)：线程的入口函数，即线程启动后会执行writer函数
    //读取线程和写入线程通过生产者-消费者模式实现配合，读取线程作为生产者生成数据
    //写入线程作为消费者消费数据，写入线程thread writers在读取线程创建之前启动
    //写入线程启动后，进入writer函数的无限循环，等待读取线程生产数据，
    //当读取线程生产一定量数据后，写入线程会从队列中取出数据，批量写入数据库
    thread writers(writer); // 创建写入线程
    //writer函数通过检查total_num-mytmp的值，监控数据积累情况，数据每达到100w条，执行：
    //设置sys_writing=true,通知读取线程正在写入，避免冲突，调用do_writer函数，将链表数据批量写入database目录的文件中
    //写入完成后，将sys_writing设置为false，通知读取线程写入完成，允许读取线程继续存储数据
#ifdef DEBUGING
    cout << "已创建写入线程" << endl; // 调试信息：写入线程已创建
#endif
    // 设置最后一个文件流到文件开头
    //seekg：设置文件流的读取位置
    //ios::beg：从文件开头开始读取,（ios::beg）0字节的位置，即文件的起始位置
    //infile[Max_thread - 1]：最后一个文件流
    //最后一个文件流不仅用于计算分割点，本身也需要处理文章的最后一部分，计算完所有分割点后，
    //最后一个文件流指针恰好是最后一个分割点，正好作为自己的起始位置，避免多个文件同时移动指针的混乱情况
    infile[Max_thread - 1].seekg(0, ios::beg); // 设置最后一个文件流到文件开头
#ifdef DEBUGING
    cout << "需要创建的线程数:" << Max_thread << endl; // 调试信息：输出线程数
#endif

    for (int i = 0; i < Max_thread - 1; i++) { // 创建前Max_thread-1个读取线程
#ifdef DEBUGING
        cout << "正在创建线程" << i << endl; // 调试信息：正在创建线程
#endif
        //记录此时最后一个文件流的指针位置，作为当前线程的起始位置
        DWORD startpoi = (DWORD)infile[Max_thread - 1].tellg(); // 记录起始位置
        infile[Max_thread - 1].seekg((i + 1) * offset); // 移动到下一个分割点
        char tmpchar; // 临时字符变量
        //初始分割按offset = filesize / Max_thread，这种分割方式不考虑标签边界，可能导致XML标签从中间截断
        //因此需要向前搜索最近的>，确保分割点位于标签边界
        while (infile[Max_thread - 1].get(tmpchar)) { // 读取字符直到找到标签结束
            if (tmpchar == '>') { // 找到标签结束符
                DWORD tmpe = (DWORD)infile[Max_thread - 1].tellg(); // 记录结束位置
                alive_thread_initial++; // 增加存活线程计数
                //reader:线程的入口函数，线程启动后会执行reader函数
                //ref(infile[i])：传递(infile[i])的引用，文件流引用，用于传递文件流给线程，std::ref用于传递引用，避免复制
                //startpoi：线程处理的起始位置
                //tmpe：线程处理的结束位置
                //i：线程ID，用于标识当前线程的唯一性
                //std::thread的参数是灵活的，根据我们设计的线程函数来传参，std::thread构造函数会将后续参数按顺序
                //传递给参数列表中的线程函数
                readers[i] = new thread(reader, ref(infile[i]), startpoi, tmpe, i); // 创建读取线程
#ifdef DEBUGING
                cout << "已创建线程" << i << endl; // 调试信息：线程已创建
#endif
                //当当前活跃线程数达到或超出系统允许的总线程数时，进入循环
                //当活跃线程数达到限制时，暂停创建新线程，等待已有线程完成后再继续创建
                while (alive_thread_initial >= TOTAL_THREAD) { // 等待线程数不超过限制
                    //如果sys_writing为false，说明当前不是写入状态
                    if (!sys_writing)cout << "已读取:" << total_num << endl; // 输出读取的记录数
                    else cout << "写入中:" << total_num << endl; // 输出写入的记录数
                    Sleep(1000); // 等待1秒
                }
                //break不放在if{}外面，否则循环会在第一次读取字符后立即退出，无法完成寻找>的任务
                break; // 退出字符读取循环
            }
        }
    }

    // 创建最后一个线程，最后一个线程的结束位置是文件末尾，无需搜索>来确定，因此可以单独处理
    alive_thread_initial++; // 增加存活线程计数
    readers[Max_thread - 1] = new thread( // 创建最后一个读取线程
        reader, // 线程函数
        ref(infile[Max_thread - 1]), // 文件流引用
        (DWORD)infile[Max_thread - 1].tellg(), // 起始位置
        (DWORD)filesize - 1, // 结束位置（文件末尾）
        Max_thread - 1 // 线程ID
        );
#ifdef DEBUGING
    cout << "Create Thread " << Max_thread - 1 << endl; // 调试信息：创建最后一个线程
#endif

    // 等待所有读取线程完成
    while (alive_thread_initial > 0) { // 循环直到所有线程完成
        if (!sys_writing)cout << "已读取:" << total_num << endl; // 输出读取进度
        else cout << "写入中:" << total_num << endl; // 输出写入进度
        Sleep(1000); // 等待1秒
    }
    cout << "读取完成，总记录数:" << total_num << endl; // 输出读取完成信息

    // 等待写入线程完成
    writing_finished = true; // 设置写入完成标志，写入完成
    writers.join(); // 等待写入线程完成
    //调用join()的线程会阻塞，直到被调用的线程执行完毕
    cout << "所有数据写入完成" << endl; // 输出写入完成信息

    // 标记完成
    fstream finishes(finishDbPath, ios::out); // 创建完成标记文件
    finishes << total_num; // 写入总记录数到标记文件
    finishes.close(); // 关闭标记文件

    // 释放资源
    for (int i = 0; i < Max_thread; i++) { // 遍历所有线程
        if (readers[i] != nullptr) { // 检查线程指针是否有效
            readers[i]->join(); // 等待线程完成，调用join()的线程会阻塞，直到被调用的读取线程执行完毕
            delete readers[i]; // 删除线程对象
        }
        infile[i].close(); // 关闭文件流
    }
    delete[] infile; // 删除文件流数组

    return true; // 返回成功
}
} // 命名空间结束

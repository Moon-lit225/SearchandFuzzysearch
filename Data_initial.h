#pragma once // 防止头文件被重复包含
#include "Universal_headers.h" // 包含通用头文件
#include "User_Define_Using.h" // 包含用户自定义类型定义

namespace data_initial { // 数据初始化命名空间
using namespace std; // 使用标准命名空间

// ========== 移除所有EXP标记，恢复普通函数声明 ==========
inline DWORD Hash4(const string&); // 12位字符串哈希函数
bool initial_readers(DWORD, DWORD, bool, char*); // 多线程读取文件初始化函数
void reader(fstream&, DWORD, DWORD, DWORD); // 数据读取子线程函数
inline DWORD Write_Record(fstream&, DWORD, string&, DWORD); // 写入记录函数
inline void Create_article(string, DWORD, vector<string>&, DWORD, DWORD); // 创建文章函数
inline void do_writer(); // 文件写入逻辑函数
void writer(); // 数据写入子线程函数
inline void push_wz(string, DWORD); // 推送文章数据函数
inline void push_year(string, DWORD); // 推送年份数据函数
inline void push_author(string, DWORD); // 推送作者数据函数
inline bool gotchar(fstream&, DWORD, char&); // 从文件中获取字符函数
inline LPCWSTR stringtolstr(string); // 字符串转换为宽字符串函数
template<typename T> inline void sort(vector<T>&, int, int); // 模板排序函数
class out_string; // 输出数据存储类声明
extern std::atomic<long long> total_num; // 全局原子计数器，用于统计总数
}

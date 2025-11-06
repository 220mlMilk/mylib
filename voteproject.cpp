#define _CRT_SECURE_NO_WARNINGS


#include "voteproject.h"
#include "lab.h"
#include "app.h"


// -------------------------- 9. 程序入口 --------------------------
int main() {
    load_data();  // 启动时加载历史数据（文档数据持久化需求）
    main_menu();// 显示主页面菜单
    //zjh  一般来说 main_menu是个死循环，只有case4才能退出结束进程
    return 0;
}
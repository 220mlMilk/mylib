#define _CRT_SECURE_NO_WARNINGS

#include "app.h"


// -------------------------- 3. 全局数据存储（文档数据持久化基础） --------------------------

VoteTime g_vote_time = { 2025, 11, 1, 2025, 11, 10 };
int g_daily_vote_limit = 1;  // 选民日投票上限（文档初始值1次）

Voter g_voters[MAX_VOTERS] = { 0 };               // 注册选民列表            //zjh 前面定义过的一个结构体
CandidateApply g_applies[MAX_APPLIES] = { 0 };    // 备选对象申请列表        //zjh 前面定义过的一个结构体
Candidate g_candidates[MAX_CANDIDATES] = { 0 };   // 正式备选对象列表        //zjh 前面定义过的一个结构体
int g_voter_count = 0;         // 已注册选民数
int g_apply_count = 0;         // 待审核申请数
int g_candidate_count = 0;     // 正式备选对象数



// -------------------------- 6. 选民功能（文档选1、选2流程） --------------------------

// 6.1 选民注册（文档选2：用户名→手机号→密码，含空格返回对应步骤）
void voter_register() {

    char name[MAX_NAME], phone[MAX_PHONE], pwd[MAX_PWD];
retry_name:
    system("cls");

    printf("==================== 选民注册 ====================\n");

    // 用户名输入（含空格返回主菜单）
    printf("请输入注册用户名（用户名不含空格，输入空格则返回主菜单）：\n");
    //getchar();
    fgets(name, MAX_NAME, stdin);   /* zjh   从标准输入读取最多MAX_NAME个字符到name数组中，
                                             若用户输入的用户名长度小于MAX_NAME - 1，则会读取到换行符\n为止。
                                              (相当于scanf多了一个字数限制）     */


    name[strcspn(name, "\n")] = '\0';
    if (has_space(name)) {
        printf("用户名含空格，返回主菜单！\n");
        system("pause");
        return;
    }

    // 检查用户名重复
    for (int i = 0; i < g_voter_count; i++) {
        if (strcmp(g_voters[i].name, name) == 0) {
            printf("用户名已重复，请重新输入！\n");
            system("pause");
            system("cls");
            //clear_input_buffer();
            goto retry_name;
        }
    }

    // 手机号输入（含空格返回用户名输入步骤）
    printf("请输入手机号（11位，不可含空格）：\n");
    fgets(phone, MAX_PHONE, stdin);
    phone[strcspn(phone, "\n")] = '\0';
    if (has_space(phone) || strlen(phone) != 11) {
        printf("手机号格式错误，全部重新输入！\n");
        system("pause");
        //clear_input_buffer();
        goto retry_name;
    }

    // 检查手机号重复
    for (int i = 0; i < g_voter_count; i++) {
        if (strcmp(g_voters[i].phone, phone) == 0) {
            printf("手机号已重复，全部重新输入！\n");
            system("pause");
            clear_input_buffer();
            goto retry_name;
        }
    }

    // 密码输入（含空格/非法字符返回用户名输入步骤）
//retry_pwd:

   /* int ch;
    int i = 0;

    printf("请输入密码（仅数字+字母，不可含空格）：");
    clear_input_buffer();

    ch = _getch();
    while (1) {
        if (ch == '\r') break;
        else if (ch == '\b' && i > 0) {
            i--;    //退格
            printf("\b \b");
        }
        else if (isalnum((unsigned char)ch) && i < MAX_PWD - 1) {
            pwd[i] = ch;
            i++;
            printf("*");
        }
        ch = _getch();
    }*/

    int i = 0;
    int ch;
retry_pwd:
    i = 0;
    system("cls");
    printf("==================== 选民注册 ====================\n");
    printf("请输入注册用户名（用户名不含空格，输入空格则返回主菜单）：\n");
    printf("%s\n", name);
    printf("请输入手机号（11位，不可含空格）：\n");
    printf("%s\n", phone);
    printf("请输入密码(密码含空格则返回上一页）:\n");
    ch = _getch();
    while (1) {
        if (ch == '\r') break;
        else if (ch == '\b' && i > 0) {
            i--;    //退格
            printf("\b \b");
        }
        else if (i < MAX_PWD - 1) {
            if (isalnum((unsigned char)ch) || ch == ' ') {
                pwd[i] = ch;
                i++;
                printf("*");
            }
        }
        ch = _getch();
    }


    pwd[i] = '\0'; // 添加结束符


    pwd[strcspn(pwd, "\n")] = '\0';
    if (!is_pwd_valid(pwd)) {
        printf("\n密码格式错误，返回用户名输入！\n");
        system("pause");
        clear_input_buffer();
        goto retry_name;
    }

    // 保存选民信息
    Voter new_voter = { 0 };
    strcpy(new_voter.name, name);
    strcpy(new_voter.phone, phone);
    strcpy(new_voter.pwd, pwd);
    new_voter.daily_votes = 0;
    new_voter.total_votes = 0;
    new_voter.is_registered = 1;

    g_voters[g_voter_count++] = new_voter;
    save_data();
    printf("\n注册成功！返回主菜单。\n");
    system("pause");
}

// 6.2 选民登录（文档选1：输入密码，错误重输，含空格返回主菜单）
int voter_login() {
    char name[MAX_NAME], pwd[MAX_PWD];
    system("cls");         //zjh  清空之前的界面
    printf("==================== 选民登录 ====================\n");

    // 输入用户名（含空格返回主菜单）
    printf("请输入用户名（输入空格则返回主菜单）：\n");
    fgets(name, MAX_NAME, stdin);

    name[strcspn(name, "\n")] = '\0';

    if (has_space(name)) {
        printf("用户名含空格，返回主菜单！\n");
        system("pause");
        return -1;
    }

    // 查找用户名是否存在
    int voter_idx = -1;

    for (int i = 0; i < g_voter_count; i++) {
        if (strcmp(g_voters[i].name, name) == 0 && g_voters[i].is_registered) {  
            voter_idx = i;
            break;
        }
    }
    if (voter_idx == -1) {
        printf("用户名未注册，返回主菜单！\n");
        system("pause");
        return -1;
    }

    // 输入密码（含空格返回主菜单，错误重输）
retry_pwd:
    system("cls");         //zjh  清空之前的界面
    printf("==================== 选民登录 ====================\n");
    printf("请输入用户名（输入空格则返回主菜单）：\n");
    printf("%s\n", name);
    int i = 0;
    int ch;
    printf("请输入密码(输入空格则返回主菜单）：\n");
    ch = _getch();
    while (1) {
        if (ch == '\r') break;
        else if (ch == '\b' && i > 0) {
            i--;    //退格
            printf("\b \b");
        }
        else if (i < MAX_PWD - 1) {
            if (isalnum((unsigned char)ch) || ch == ' ') {
                pwd[i] = ch;
                i++;
                printf("*");
            }
        }
        ch = _getch();
    }
   
    pwd[i] = '\0'; // 添加结束符
    if (has_space(pwd)) {
        printf("\n密码含空格，返回主菜单！\n");
        system("pause");
        return -1;
    }

    if (strcmp(g_voters[voter_idx].pwd, pwd) != 0) {
        printf("\n密码错误，请重新输入！\n");
        system("pause");
        //clear_input_buffer();
        goto retry_pwd;
    }

    printf("\n登录成功！\n");
    system("pause");
    return voter_idx; // 返回登录选民索引
}

// 6.3 申请成为备选对象（文档111：输入简历，含空格返回11菜单）
void apply_candidate(int voter_idx) {
    system("cls");
    printf("==================== 申请备选对象 ====================\n");

    // 检查投票时间（超时返回11菜单）
    if (!is_vote_time_valid()) {
        printf("投票时间已结束，返回选民菜单！\n");
        system("pause");
        return;
    }

    // 输入简历（含空格返回11菜单）
    char resume[MAX_RESUME];
    int ch;
    int i = 0;
    printf("请输入个人简历（含@视为返回）：\n");
    /*fgets(resume, MAX_RESUME, stdin);*/

    memset(resume, 0, sizeof(resume));
    /*ch = _getch();*/
    while (1) {

        ch = _getch();

        if (ch == '\r') break;
        else if (ch == '\b' && i > 0) {
            i--;    //退格
            printf("\b \b");
        }

        else if (i < MAX_RESUME - 1) {

            resume[i] = ch;
            i++;
            printf("%c", ch);

        }

    }


    resume[strcspn(resume, "\r")] = '\0';
    for (int k = 0; k < MAX_RESUME; k++) {
        if (resume[k] == '@') {
            printf("\n简历含@，返回选民菜单！\n");
            system("pause");
            return;
        }
    }
    /*if (has_space(resume)) {
        printf("简历含空格，返回选民菜单！\n");
        system("pause");
        return;
    }*/

    // 检查重复申请
    for (int i = 0; i < g_apply_count; i++) {
        if (strcmp(g_applies[i].phone, g_voters[voter_idx].phone) == 0 && g_applies[i].is_pending) {
            printf("\n您已提交申请，无需重复提交！\n");
            system("pause");
            return;
        }
    }
    for (int i = 0; i < g_candidate_count; i++) {
        if (strcmp(g_candidates[i].phone, g_voters[voter_idx].phone) == 0) {
            printf("\n您已提交申请，无需重复提交！\n");
            system("pause");
            return;
        }
    }

    // 保存申请
    CandidateApply new_apply = { 0 };
    strcpy(new_apply.name, g_voters[voter_idx].name);
    strcpy(new_apply.phone, g_voters[voter_idx].phone);
    strcpy(new_apply.resume, resume);
    new_apply.is_pending = 1;

    g_applies[g_apply_count++] = new_apply;
    save_data();
    printf("\n申请提交成功！按任意键返回选民菜单...\n");
    /*getchar();*/
    system("pause"); // 替换getchar()，避免吞键问题
    return;
}

// 6.4 投票功能（文档112：日上限检测，输入“备选数+1”返回11菜单）
void vote_candidate(int voter_idx) {
    system("cls");
    printf("==================== 投票功能 ====================\n");

    // 检查投票时间（超时返回11菜单）
    if (!is_vote_time_valid()) {
        printf("投票时间已结束，返回选民菜单！\n");
        system("pause");
        return;
    }

    // 检查日投票上限
    if (g_voters[voter_idx].daily_votes >= g_daily_vote_limit) {
        printf("您今日投票数已达上限（%d次），返回选民菜单！\n", g_daily_vote_limit);
        system("pause");
        return;
    }

    // 无正式备选对象
    if (g_candidate_count == 0) {
        printf("暂无正式备选对象，无法投票！\n");
        system("pause");
        return;
    }

    // 显示备选对象列表
    printf("当前正式备选对象（共%d个）：\n", g_candidate_count);
    for (int i = 0; i < g_candidate_count; i++) {
        printf("%d. 姓名：%s | 手机号：%s\n", i + 1, g_candidates[i].name, g_candidates[i].phone);
    }
    printf("请输入投票序号（输入“%d”返回上一步）：", g_candidate_count + 1);

    // 输入投票序号
    int choice;
    if (scanf("%d", &choice) != 1) {
        clear_input_buffer();
        printf("输入无效，请重新操作！\n");
        system("pause");
        return;
    }
    clear_input_buffer();

    // 返回11菜单（输入序号=备选数+1）
    if (choice == g_candidate_count + 1) {
        printf("返回选民菜单！\n");
        system("pause");
        return;
    }

    // 验证序号合法性
    if (choice < 1 || choice > g_candidate_count) {
        printf("序号无效，请重新操作！\n");
        system("pause");
        return;
    }

    // 更新票数与投票次数
    g_candidates[choice - 1].vote_count++;
    g_voters[voter_idx].daily_votes++;
    g_voters[voter_idx].total_votes++;
    save_data();

    printf("投票成功！您今日已投票%d次（上限%d次）\n", g_voters[voter_idx].daily_votes, g_daily_vote_limit);
    system("pause");
}

// 6.5 查询投票情况（文档113：显示结果，按任意键返回11菜单）
void query_vote_status() {
    system("cls");
    printf("==================== 投票情况查询 ====================\n");

    if (g_candidate_count == 0) {
        printf("暂无正式备选对象，无投票数据！\n");
    }
    else {
        printf("正式备选对象得票情况：\n");
        for (int i = 0; i < g_candidate_count; i++) {
            printf("姓名：%s | 手机号：%s | 得票数：%d\n",
                g_candidates[i].name, g_candidates[i].phone, g_candidates[i].vote_count);
        }
    }

    printf("按任意键返回选民菜单...\n");
    getchar();
}

// 6.6 搜索参选对象（文档114：含空格返回，不存在重输，上限无法投票）
void search_candidate(int voter_idx) {
    system("cls");
    printf("==================== 搜索参选对象 ====================\n");

    // 检查投票时间（超时返回11菜单）
    if (!is_vote_time_valid()) {
        printf("投票时间已结束，返回选民菜单！\n");
        system("pause");
        return;
    }

    // 输入搜索姓名（含空格返回11菜单）
retry_search:
    char name[MAX_NAME];
    printf("请输入参选对象姓名（含空格视为返回）：");
    fgets(name, MAX_NAME, stdin);
    name[strcspn(name, "\n")] = '\0';
    if (has_space(name)) {
        printf("姓名含空格，返回选民菜单！\n");
        system("pause");
        return;
    }

    // 查找备选对象
    int target_idx = -1;
    for (int i = 0; i < g_candidate_count; i++) {
        if (strcmp(g_candidates[i].name, name) == 0) {
            target_idx = i;
            break;
        }
    }

    // 未找到重输
    if (target_idx == -1) {
        printf("用户不存在，请重新输入！\n");
        system("pause");
        clear_input_buffer();
        goto retry_search;
    }

    // 显示搜索结果
    printf("找到参选对象：\n");
    printf("姓名：%s | 手机号：%s | 简历：%s | 当前得票数：%d\n",
        g_candidates[target_idx].name, g_candidates[target_idx].phone,
        g_candidates[target_idx].resume, g_candidates[target_idx].vote_count);

    // 检查日投票上限（上限无法投票）
    if (g_voters[voter_idx].daily_votes >= g_daily_vote_limit) {
        printf("您今日投票数已达上限，无法投票！按任意键返回...\n");
        getchar();
        return;
    }

    // 确认投票
    printf("是否为该对象投票？（1=是，0=否）：");
    int choice;
    if (scanf("%d", &choice) != 1 /*返回值为输入数据个数*/ || (choice != 0 && choice != 1)) {
        clear_input_buffer();
        printf("输入无效，返回选民菜单！\n");
        system("pause");
        return;
    }
    clear_input_buffer();

    // 投票逻辑
    if (choice == 1) {
        g_candidates[target_idx].vote_count++;
        g_voters[voter_idx].daily_votes++;
        g_voters[voter_idx].total_votes++;
        save_data();
        printf("投票成功！按任意键返回...\n");
    }
    else {
        printf("取消投票，按任意键返回...\n");
    }
    getchar();
}

// 6.7 选民菜单（文档11：1-6选项，对应申请/投票/查询等功能）
void voter_menu(int voter_idx) {
    int choice;
    while (1) {
        system("cls");
        printf("==================== 选民菜单 ====================\n");
        printf("1. 申请成为备选对象\n");
        printf("2. 投票\n");
        printf("3. 查询投票情况\n");
        printf("4. 搜索参选对象\n");
        printf("5. 修改密码\n");
        printf("6. 上一步（返回主菜单）\n");
        printf("===================================================\n");
        printf("请输入选项（1-6）：");

        if (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            printf("输入无效，请重新选择！\n");
            system("pause");
            continue;
        }
        clear_input_buffer();

        switch (choice) {
        case 1:
            apply_candidate(voter_idx);
            break;
        case 2: 
            vote_candidate(voter_idx); 
            break;
        case 3: 
            query_vote_status(); 
            break;
        case 4: 
            search_candidate(voter_idx); 
            break;
        case 5:
            voter_chgepsw(voter_idx);
            break;
        case 6:
            printf("返回主菜单！\n");
            system("pause");
            main_menu();
        default:
            printf("选项无效（1-6），请重新输入！\n");
            system("pause");
            voter_menu(voter_idx);
        }
    }
}

/*  1-5 选民菜单
void voter_menu(int voter_idx) {
    int choice;
    while (1) {
        system("cls");
        printf("==================== 选民菜单 ====================\n");
        printf("1. 申请成为备选对象\n");
        printf("2. 投票\n");
        printf("3. 查询投票情况\n");
        printf("4. 搜索参选对象\n");
        printf("5. 上一步（返回主菜单）\n");
        printf("===================================================\n");
        printf("请输入选项（1-5）：");

        if (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            printf("输入无效，请重新选择！\n");
            system("pause");
            continue;
        }
        clear_input_buffer();

        switch (choice) {
        case 1:
            apply_candidate(voter_idx);
            break;
        case 2: 
            vote_candidate(voter_idx); 
            break;
        case 3: 
            query_vote_status(); 
            break;
        case 4: 
            search_candidate(voter_idx); 
            break;
        case 5:
            printf("返回主菜单！\n");
            system("pause");
            return;
        default:
            printf("选项无效（1-5），请重新输入！\n");
            system("pause");
            break;
        }
    }
}*/

//6.8 
void voter_chgepsw(int voter_idx) {

    system("cls");

    printf("==================== 密码修改 ====================\n");
    printf("是否修改密码\n");
    printf("1----是\n");
    printf("2----否，返回登陆界面\n");

    int input = -1;

    scanf("%d", &input);

    while(1) {
        if (input == 1) { //修改
            
            int i;
            int ch;
            char pwd[MAX_PWD];
        retry_pwd:           
            i = 0;
            printf("请输入新的密码(输入空格则返回登录界面）：\n");
            ch = _getch();
            while (1) {
                if (ch == '\r') break;
                else if (ch == '\b' && i > 0) {
                    i--;    //退格
                    printf("\b \b");
                }
                else if (i < MAX_PWD - 1) {
                    if (isalnum((unsigned char)ch) || ch == ' ') {
                        pwd[i] = ch;
                        i++;
                        printf("*");
                    }
                }
                ch = _getch();
            }

            pwd[i] = '\0'; // 添加结束符
            if (has_space(pwd)) {
                printf("\n密码含空格，返回登录界面！\n");
                system("pause");
                voter_menu(voter_idx);
            }

            if (strcmp(g_voters[voter_idx].pwd, pwd) == 0) {
                printf("\n新密码与原密码不能一致！请重新输入\n");
                system("pause");
                
                goto retry_pwd;
            }

            strcpy(g_voters[voter_idx].pwd, pwd);

            printf("\n修改成功！\n");
            
            system("pause");

            getchar();
            voter_menu(voter_idx);

        }
        else if (input == 2) { //不修改
            getchar();
            voter_menu(voter_idx);
        }
        else {               //重新输入 
            getchar();
            voter_chgepsw(voter_idx);
        }
    }
}



// -------------------------- 7. 管理员功能（文档选3流程） --------------------------
// 7.1 管理员登录（文档选3：输入密码，含空格返回主菜单，错误重输）
int admin_login() {
    char pwd[MAX_PWD];
retry_pwd:

    system("cls");
    printf("==================== 管理员登录 ====================\n");


    //retry_pwd:
    int i = 0;
    int ch;
    printf("请输入密码(密码含空格则返回上一页）:\n");
    ch = _getch();
    while (1) {
        if (ch == '\r') break;
        else if (ch == '\b' && i > 0) {
            i--;    //退格
            printf("\b \b");
        }
        else if (i < MAX_PWD - 1) {
            if (isalnum((unsigned char)ch) || ch == ' ') {
                pwd[i] = ch;
                i++;
                printf("*");
            }
        }
        ch = _getch();
    }
    /* else if (isalnum((unsigned char)ch) || ch == ' '  && i < MAX_PWD - 1) {
         pwd[i] = ch;
         i++;
         printf("*");
     }
     ch = _getch();
 }*/
    pwd[i] = '\0'; // 添加结束符

    // 含空格返回主菜单
    if (has_space(pwd)) {
        printf("\n密码含空格，返回主菜单！\n");
        system("pause");
        return 0;
    }

    // 密码错误重输
    if (strcmp(pwd, ADMIN_PWD) != 0) {
        printf("\n密码错误，请重新输入！\n");
        system("pause");
        // clear_input_buffer();
        goto retry_pwd;
    }

    printf("\n管理员登录成功！\n");
    system("pause");
    return 1;
}

//7.2 修改投票时间（文档31：年份为0退出，超时禁止投票）
void modify_vote_time() {
    int year, month, day;
    int end_year, end_month, end_day;
feileishen:
    system("cls");
    printf("==================== 修改投票时间 ====================\n");
    printf("当前投票时间：%d年%d月%d日 至 %d年%d月%d日\n",
        g_vote_time.start_year, g_vote_time.start_month, g_vote_time.start_day,
        g_vote_time.end_year, g_vote_time.end_month, g_vote_time.end_day);

    // 输入新开始时间（含空格退出）
    printf("请输入新的开始时间（格式：xxxx xx xx，年份为0时返回管理员菜单）：\n");



    // 验证输入格式（必须是3个整数）
    if (scanf("%d %d %d", &year, &month, &day) != 3) {
        printf("错误：输入格式不正确！请输入3个整数（年 月 日）。\n");
        system("pause");
        clear_input_buffer();
        goto feileishen;
    }

    if (year == 0) {
        printf("用户返回上一步");
        system("pause");
        return;
    }

    // 验证年份范围（合理范围：1-9999，可根据需求调整）
    if (year < 1 || year > 9999) {
        printf("错误：年份输入无效！年份应在1-9999之间。\n");
        system("pause");
        return;
    }

    // 验证月份范围（1-12）
    if (month < 1 || month > 12) {
        printf("错误：月份输入无效！月份应在1-12之间。\n");
        system("pause");
        return;
    }

    // 验证日期（结合年、月判断天数是否合法）
    int maxDay = getDaysInMonth(year, month);
    if (day < 1 || day > maxDay) {
        printf("错误：日期输入无效！%d年%d月共有%d天，请输入1-%d之间的日期。\n", year, month, maxDay, maxDay);
        system("pause");
        return;
    }



    printf("请输入新的结束时间（格式：xxxx xx xx，年份为0时返回管理员菜单）：\n");



    // 验证输入格式（必须是3个整数）
    if (scanf("%d %d %d", &end_year, &end_month, &end_day) != 3) {
        printf("错误：输入格式不正确！请输入3个整数（年 月 日）。\n");
        system("pause");
        clear_input_buffer();
        goto feileishen;
    }

    if (end_year == 0) {
        printf("用户返回上一步");
        system("pause");
        return;
    }

    // 验证年份范围（合理范围：1-9999，可根据需求调整）
    if (end_year < 1 || end_year > 9999) {
        printf("错误：年份输入无效！年份应在1-9999之间。\n");
        system("pause");
        return;
    }

    // 验证月份范围（1-12）
    if (end_month < 1 || end_month > 12) {
        printf("错误：月份输入无效！月份应在1-12之间。\n");
        system("pause");
        return;
    }

    // 验证日期（结合年、月判断天数是否合法）
    getDaysInMonth(end_year, end_month);
    if (end_day < 1 || end_day > maxDay) {
        printf("错误：日期输入无效！%d年%d月共有%d天，请输入1-%d之间的日期.\n", end_year, end_month, maxDay, maxDay);
        system("pause");
        return;
    }

    // 对比开始时间与结束时间（结束时间要大于开始时间）
    int bangbangbangbang = isEndTimeAfterStartTime(year, month, day, end_year, end_month, end_day);
    if (!bangbangbangbang)
    {
        printf("错误：结束时间应大于开始时间，返回管理员菜单！\n");
        system("pause");
        return;
    }





    // 更新投票时间
    g_vote_time.start_year = year;
    g_vote_time.start_month = month;
    g_vote_time.start_day = day;
    g_vote_time.end_year = end_year;
    g_vote_time.end_month = end_month;
    g_vote_time.end_day = end_day;
    save_data();

    printf("投票时间修改成功！新时间：%d年%d月%d日 至 %d年%d月%d日\n", year, month, day, end_year, end_month, end_day);
    system("pause");
}

// 7.3 审核备选对象（文档32：按报名顺序显示，通过后重排，超时返回3菜单）
void audit_candidate() {
    system("cls");
    printf("==================== 审核备选对象 ====================\n");

    // 检查投票时间（超时返回3菜单）
    if (!is_vote_time_valid()) {
        printf("投票时间已结束，返回管理员菜单！\n");
        system("pause");
        return;
    }

    // 无待审核申请
    if (g_apply_count == 0) {
        printf("暂无待审核的备选对象申请，返回管理员菜单！\n");
        system("pause");
        return;
    }

    // 显示待审核列表（按报名顺序）
    printf("待审核申请（共%d个，按报名顺序排列）：\n", g_apply_count);
    for (int i = 0; i < g_apply_count; i++) {
        printf("%d. 姓名：%s | 手机号：%s | 简历：%s\n",
            i + 1, g_applies[i].name, g_applies[i].phone, g_applies[i].resume);
    }
    printf("请输入审核序号（输入“%d”返回上一步）：", g_apply_count + 1);

    // 输入审核选择
    int choice;
    if (scanf("%d", &choice) != 1) {
        clear_input_buffer();
        printf("输入无效，请重新操作！\n");
        system("pause");
        audit_candidate();
        return;
    }
    clear_input_buffer();

    // 返回3菜单
    if (choice == g_apply_count + 1) {
        printf("返回管理员菜单！\n");
        system("pause");
        return;
    }

    // 验证序号合法性
    if (choice < 1 || choice > g_apply_count) {
        printf("序号无效，请重新操作！\n");
        system("pause");
        audit_candidate();
        return;
    }

    // 审核通过：转移到正式备选列表
    Candidate new_candidate = { 0 };
    strcpy(new_candidate.name, g_applies[choice - 1].name);
    strcpy(new_candidate.phone, g_applies[choice - 1].phone);
    strcpy(new_candidate.resume, g_applies[choice - 1].resume);
    new_candidate.vote_count = 0;

    g_candidates[g_candidate_count++] = new_candidate;

    // 移除已通过申请（后续申请前移重排）
    for (int i = choice - 1; i < g_apply_count - 1; i++) {
        g_applies[i] = g_applies[i + 1];
    }
    g_apply_count--;
    save_data();

    printf("审核通过！该申请人已成为正式备选对象，按任意键继续审核...\n");
    getchar();
    audit_candidate(); // 自动刷新审核列表
}

// 7.4 修改投票次数（文档33：输入1-10有效，其他退出，超时返回3菜单）
void modify_vote_limit() {
    system("cls");
    printf("==================== 修改日投票上限 ====================\n");
    printf("当前日投票上限：%d次\n", g_daily_vote_limit);
    printf("请输入新上限（1-10，其他字符退出）：\n");

    int new_limit;
    if (scanf("%d", &new_limit) != 1) {
        clear_input_buffer();
        printf("输入无效，退出修改！\n");
        system("pause");
        return;
    }
    clear_input_buffer();

    // 范围校验（1-10有效）
    if (new_limit < 1 || new_limit > 10) {
        printf("超出范围（1-10），退出修改！\n");
        system("pause");
        return;
    }

    // 检查投票时间（超时返回3菜单）
    if (!is_vote_time_valid()) {
        printf("投票时间已结束，退出修改！\n");
        system("pause");
        return;
    }

    // 更新上限
    g_daily_vote_limit = new_limit;
    save_data();
    printf("日投票上限修改成功！新上限：%d次\n", new_limit);
    system("pause");
}

// 7.5 查询投票情况（文档34：显示详情，按任意键返回3菜单）
void admin_query_vote() {
    system("cls");
    printf("==================== 管理员投票查询 ====================\n");

    if (g_candidate_count == 0) {
        printf("暂无正式备选对象，无投票数据！\n");
    }
    else {
        printf("正式备选对象得票详情：\n");
        for (int i = 0; i < g_candidate_count; i++) {
            printf("姓名：%s | 手机号：%s | 简历：%s | 得票数：%d\n",
                g_candidates[i].name, g_candidates[i].phone,
                g_candidates[i].resume, g_candidates[i].vote_count);
        }
    }

    printf("按任意键返回管理员菜单...\n");
    getchar();
}

// 7.6 查看注册信息（文档35：显示选民姓名/手机号/投票次数，按任意键返回）
void view_register_info() {
    system("cls");
    printf("==================== 选民注册信息 ====================\n");

    if (g_voter_count == 0) {
        printf("暂无注册选民信息！\n");
    }
    else {
        printf("注册选民列表（共%d人）：\n", g_voter_count);
        for (int i = 0; i < g_voter_count; i++) {
            printf("姓名：%s | 手机号：%s | 当日投票：%d次 | 总投票：%d次\n",
                g_voters[i].name, g_voters[i].phone,
                g_voters[i].daily_votes, g_voters[i].total_votes);
        }
    }

    printf("按任意键返回管理员菜单...\n");
    getchar();//getchar()等待用户按下任意键，确保用户有足够时间阅读提示信息，再继续后续的菜单交互流程。
}

//7.6删除选民
void delete_voter() {
    system("cls");
    printf("==================== 删除选民 ====================\n");

    // 检查是否有注册选民
    if (g_voter_count == 0) {
        printf("暂无注册选民信息！\n");
        system("pause");
        return;
    }

    // 显示选民列表
    printf("注册选民列表（共%d人）：\n", g_voter_count);
    for (int i = 0; i < g_voter_count; i++) {
        printf("%d. 姓名：%s | 手机号：%s | 当日投票：%d次 | 总投票：%d次\n",
            i + 1, g_voters[i].name, g_voters[i].phone,
            g_voters[i].daily_votes, g_voters[i].total_votes);
    }

    // 输入要删除的选民序号
    printf("\n请输入要删除的选民序号（1-%d，输入0取消）：", g_voter_count);
    int choice;
    if (scanf("%d", &choice) != 1) {
        clear_input_buffer();
        printf("输入无效，取消操作！\n");
        system("pause");
        return;
    }
    clear_input_buffer();

    // 检查输入是否有效
    if (choice == 0) {
        printf("取消删除操作！\n");
        system("pause");
        return;
    }

    if (choice < 1 || choice > g_voter_count) {
        printf("序号无效，返回管理员菜单！\n");
        system("pause");
        return;
    }

    int delete_index = choice - 1;

    // 显示要删除的选民信息并确认
    printf("\n即将删除以下选民：\n");
    printf("姓名：%s\n", g_voters[delete_index].name);
    printf("手机号：%s\n", g_voters[delete_index].phone);
    printf("当日投票次数：%d\n", g_voters[delete_index].daily_votes);
    printf("总投票次数：%d\n", g_voters[delete_index].total_votes);

    printf("\n确认删除吗？(1=确认，0=取消)：");
    int confirm;
    if (scanf("%d", &confirm) != 1) {
        clear_input_buffer();
        printf("输入无效，取消操作，返回管理员菜单！\n");
        system("pause");
        return;
    }
    clear_input_buffer();

    if (confirm != 1) {
        printf("取消删除操作，返回管理员菜单！\n");
        system("pause");
        return;
    }

    // 检查并删除相关的申请记录
    char target_phone[MAX_PHONE];
    strcpy(target_phone, g_voters[delete_index].phone);

    // 删除该选民的申请记录（如果有）
    for (int i = 0; i < g_apply_count; i++) {
        if (strcmp(g_applies[i].phone, target_phone) == 0) {
            // 移动后续申请记录前移
            for (int j = i; j < g_apply_count - 1; j++) {
                g_applies[j] = g_applies[j + 1];
            }
            g_apply_count--;
            printf("已删除该选民的申请记录。\n");
            break;
        }
    }

    // 删除选民记录
    for (int i = delete_index; i < g_voter_count - 1; i++) {
        g_voters[i] = g_voters[i + 1];
    }
    g_voter_count--;

    // 重置最后一个位置的数据（可选，但更安全）
    memset(&g_voters[g_voter_count], 0, sizeof(Voter));

    // 保存更改
    save_data();

    printf("选民删除成功！\n");
    system("pause");
}

// 7.8 清除所有数据（危险操作，需要确认）
void clear_all_data() {
    system("cls");
    printf("==================== 清除所有数据 ====================\n");
    printf("警告：此操作将删除所有数据且不可恢复！\n");
    printf("包括：\n");
    printf("  - 所有选民注册信息\n");
    printf("  - 所有备选对象申请\n");
    printf("  - 所有正式备选对象\n");
    printf("  - 所有投票记录\n");
    printf("======================================================\n");

    // 双重确认机制
    printf("请输入\"CONFIRM\"进行确认（不含引号）：");
    char confirm[20];
    fgets(confirm, sizeof(confirm), stdin);
    confirm[strcspn(confirm, "\n")] = '\0';

    if (strcmp(confirm, "CONFIRM") != 0) {
        printf("确认失败，取消操作！\n");
        system("pause");
        return;
    }

    // 最终确认
    printf("您确定要清除所有数据吗？(1=确定，0=取消)：");
    int final_confirm;
    if (scanf("%d", &final_confirm) != 1) {
        clear_input_buffer();
        printf("输入无效，取消操作！\n");
        system("pause");
        return;
    }
    clear_input_buffer();

    if (final_confirm != 1) {
        printf("取消操作，返回管理员菜单！\n");
        system("pause");
        return;
    }

    // 清除内存中的数据
    // 1. 清除选民数据
    memset(g_voters, 0, sizeof(g_voters));
    g_voter_count = 0;

    // 2. 清除申请数据
    memset(g_applies, 0, sizeof(g_applies));
    g_apply_count = 0;

    // 3. 清除候选人数据
    memset(g_candidates, 0, sizeof(g_candidates));
    g_candidate_count = 0;

    // 4. 重置系统配置为默认值
    g_vote_time.start_year = 2025;
    g_vote_time.start_month = 11;
    g_vote_time.start_day = 1;
    g_vote_time.end_year = 2025;
    g_vote_time.end_month = 11;
    g_vote_time.end_day = 10;
    g_daily_vote_limit = 1;

    // 5. 保存空数据到文件（覆盖原有数据）
    save_data();

    printf("所有数据已成功清除！系统已重置为初始状态。\n");
    system("pause");
}

// 7.7 管理员菜单（1-8选项）
void admin_menu() {
    int choice;
    while (1) {
        system("cls");
        printf("==================== 管理员菜单 ====================\n");
        printf("1. 修改投票时间\n");
        printf("2. 审核备选对象\n");
        printf("3. 修改投票次数\n");
        printf("4. 查询投票情况\n");
        printf("5. 查看注册信息\n");
        printf("6. 删除选民\n");           // 新增选项
        printf("7. 清除所有数据\n");
        printf("8. 上一步（返回主菜单）\n");  // 原第7项改为第8项
        printf("====================================================\n");
        printf("请输入选项（1-8）：");

        if (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            printf("输入无效，请重新选择！\n");
            system("pause");
            continue;
        }
        clear_input_buffer();

        switch (choice) {
        case 1: modify_vote_time(); break;
        case 2: audit_candidate(); break;
        case 3: modify_vote_limit(); break;
        case 4: admin_query_vote(); break;
        case 5: view_register_info(); break;
        case 6: delete_voter(); break;       // 新增功能
        case 7: clear_all_data(); break;
        case 8:
            printf("返回主菜单！\n");
            system("pause");
            return;
        default:
            printf("选项无效（1-8），请重新输入！\n");
            system("pause");
            break;
        }
    }
}

// -------------------------- 8. 主页面菜单（文档核心入口） --------------------------
void main_menu() {
    int choice;
    while (1) {
        system("cls");
        printf("==================== 模拟投票系统 ====================\n");
        printf("当前投票时间：%d年%d月%d日 至 %d年%d月%d日\n",
            g_vote_time.start_year, g_vote_time.start_month, g_vote_time.start_day,
            g_vote_time.end_year, g_vote_time.end_month, g_vote_time.end_day);

        //zjh  g_vote_time是最前面定义的存放时间的结构体变量名，后面加的“.”和start_.....或end_.....表明访问结构体变量里的变量（就是把时间显示出来）

        printf("1. 登录选民\n");
        printf("2. 注册选民\n");
        printf("3. 管理员登录\n");
        printf("4. 退出系统\n");
        printf("======================================================\n");
        printf("请输入选项（1-4）：");

        if (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            printf("输入无效，请重新选择！\n");
            system("pause");
            continue;
            /* zjh   continue为结束本次循环，开始新的一轮循环
               这里的continue对应上面的while*/
        }
        clear_input_buffer();

        switch (choice) {
        case 1: {
            int voter_idx = voter_login();
            if (voter_idx != -1) {
                voter_menu(voter_idx); // 进入选民菜单
            }
            break;
        }
        case 2:
            voter_register(); // 进入注册流程
            break;
        case 3: {
            int login_ok = admin_login();//两个作用：1、做admin_login()的功能；2、赋值login_ok
            if (login_ok) {
                admin_menu(); // 进入管理员菜单
            }
            break;
        }
        case 4:
            save_data();
            printf("感谢使用，退出系统！\n");
            exit(0);

            /*  zjh    从代码来看，主页面菜单是一个死循环。
                       代码中使用 while (1) 来构建循环结构，1 是一个恒为真的条件，因此这个循环会一直执行，
                       直到程序内部通过特定逻辑（如用户选择 “退出系统” 时执行 exit(0)）主动终止，
                       否则会持续停留在主页面菜单的交互流程中。*/

        default:
            printf("选项无效（1-4），请重新输入！\n");
            system("pause");
            //  zjh   system("pause")是 C 语言中用于控制台程序的一个指令，功能是暂停程序执行，直到用户按下任意键继续。
            break;
        }
    }
}
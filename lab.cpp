#define _CRT_SECURE_NO_WARNINGS

#include "lab.h"



extern Voter g_voters[MAX_VOTERS];               // 注册选民列表            //zjh 前面定义过的一个结构体
extern CandidateApply g_applies[MAX_APPLIES];    // 备选对象申请列表        //zjh 前面定义过的一个结构体
extern Candidate g_candidates[MAX_CANDIDATES];   // 正式备选对象列表        //zjh 前面定义过的一个结构体
extern int g_voter_count;         // 已注册选民数
extern int g_apply_count;         // 待审核申请数
extern int g_candidate_count;     // 正式备选对象数
extern VoteTime g_vote_time ;
extern int g_daily_vote_limit;  // 选民日投票上限（文档初始值1次）


// -------------------------- 4. 工具函数（文档输入校验核心） --------------------------
// 检测字符串是否含空格（含空格返回1，文档规则：视为返回上一步）
int has_space(const char* str) {
    // 先处理空指针（避免解引用 NULL 导致崩溃，增强鲁棒性）
    if (str == NULL) {
        return 0; // 空指针视为「无有效字符」，自然不含空格
    }

    // 遍历字符串，判断每个字符是否为空白字符
    while (*str != '\0') {
        if (isspace((unsigned char)*str)) {
            return 1; // 找到空白字符，直接返回 1（真）
        }
        str++; // 指针移动到下一个字符
    }

    // 循环结束：未找到空白字符（包括空字符串）
    return 0;
}

//检查当前时间是否在投票有效期内（有效返回1，文档规则：超时禁止操作）
int is_vote_time_valid() {
    time_t now;//zjh  time_t为数据类型，now为变量
    struct tm* now_tm;
    time(&now);
    now_tm = localtime(&now);

    int curr_year = now_tm->tm_year + 1900;
    int curr_month = now_tm->tm_mon + 1;
    int curr_day = now_tm->tm_mday;

    if (curr_year < g_vote_time.start_year || curr_year > g_vote_time.end_year) return 0;
    if (curr_month < g_vote_time.start_month || curr_month > g_vote_time.end_month) return 0;
    if (curr_day < g_vote_time.start_day || curr_day > g_vote_time.end_day) return 0;
    return 1;
}



// 清空输入缓冲区（避免fgets/scanf混合输入异常）
void clear_input_buffer() {
    while (getchar() != '\n');
}
// zjh 吃缓冲区的东西，吃到换行符（即末尾）为止，不需要输入，变量=getchar才用输入





// 验证密码（仅数字+字母、无空格返回1，文档选2注册需求）
int is_pwd_valid(const char* pwd) {
    if (has_space(pwd)) return 0;
    while (*pwd != '\0') {
        if (!isdigit((unsigned char)*pwd)/*不是数字*/ && !isalpha((unsigned char)*pwd)/*不是字母*/) {
            return 0;
        }
        pwd++;
    }
    return 1;
}


/**
 * 函数功能：判断某一年是否为闰年
 * 闰年规则：
 * 1. 能被4整除，但不能被100整除；
 * 2. 能被400整除（例外情况）。
 */
int isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

/**
 * 函数功能：根据年、月获取当月的最大天数
 */
int getDaysInMonth(int year, int month) {
    switch (month) {
    case 1:  // 1月：31天
    case 3:  // 3月：31天
    case 5:  // 5月：31天
    case 7:  // 7月：31天
    case 8:  // 8月：31天
    case 10: // 10月：31天
    case 12: // 12月：31天
        return 31;
    case 4:  // 4月：30天
    case 6:  // 6月：30天
    case 9:  // 9月：30天
    case 11: // 11月：30天
        return 30;
    case 2:  // 2月：平年28天，闰年29天
        return isLeapYear(year) ? 29 : 28;
    default:
        return 0;  // 月份无效时返回0（实际主函数已验证月份，此处为冗余保护）
    }
}


int isEndTimeAfterStartTime(int startYear, int startMonth, int startDay,
    int endYear, int endMonth, int endDay) {
    // 按「年→月→日」优先级对比，逻辑直接高效
    if (endYear > startYear) {
        return 1;  // 结束年更大 → 结束时间一定更大
    }
    else if (endYear == startYear) {
        if (endMonth > startMonth) {
            return 1;  // 同年，结束月更大 → 结束时间更大
        }
        else if (endMonth == startMonth) {
            return endDay > startDay;  // 同年同月，比较日（日更大返回1，否则0）
        }
    }
    // 以下情况返回0：结束年更小，或同年结束月更小，或同年同月结束日更小/相等
    return 0;
}




// -------------------------- 5. 数据持久化（文档数据保存需求） --------------------------
// 保存所有数据到二进制文件（避免程序关闭后数据丢失）
void save_data() {
    // 保存选民数据
    FILE* fp = fopen("voters.dat", "wb");
    if (fp) {
        fwrite(&g_voter_count, sizeof(int), 1, fp);
        fwrite(g_voters, sizeof(Voter), g_voter_count, fp);
        fclose(fp);
    }

    // 保存备选申请数据
    fp = fopen("applies.dat", "wb");
    if (fp) {
        fwrite(&g_apply_count, sizeof(int), 1, fp);
        fwrite(g_applies, sizeof(CandidateApply), g_apply_count, fp);
        fclose(fp);
    }

    // 保存正式备选对象数据
    fp = fopen("candidates.dat", "wb");
    if (fp) {
        fwrite(&g_candidate_count, sizeof(int), 1, fp);
        fwrite(g_candidates, sizeof(Candidate), g_candidate_count, fp);
        fclose(fp);
    }

    // 保存系统配置（投票时间+日投票上限）
    fp = fopen("config.dat", "wb");
    if (fp) {
        fwrite(&g_vote_time, sizeof(VoteTime), 1, fp);
        fwrite(&g_daily_vote_limit, sizeof(int), 1, fp);
        fclose(fp);
    }
}

// 从文件加载数据（程序启动时恢复历史数据）
void load_data() {
    FILE* fp = fopen("voters.dat", "rb");
    if (fp) {
        fread(&g_voter_count, sizeof(int), 1, fp);
        fread(g_voters, sizeof(Voter), g_voter_count, fp);
        fclose(fp);
    }

    fp = fopen("applies.dat", "rb");
    if (fp) {
        fread(&g_apply_count, sizeof(int), 1, fp);
        fread(g_applies, sizeof(CandidateApply), g_apply_count, fp);
        fclose(fp);
    }

    fp = fopen("candidates.dat", "rb");
    if (fp) {
        fread(&g_candidate_count, sizeof(int), 1, fp);
        fread(g_candidates, sizeof(Candidate), g_candidate_count, fp);
        fclose(fp);
    }

    fp = fopen("config.dat", "rb");
    if (fp) {
        fread(&g_vote_time, sizeof(VoteTime), 1, fp);
        fread(&g_daily_vote_limit, sizeof(int), 1, fp);
        fclose(fp);
    }
}
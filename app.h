#ifndef APP_H
#define APP_H

#include "voteproject.h"
#include "lab.h"



// -------------------------- 2. 数据结构定义（文档三类对象） --------------------------
// // 投票时间初始配置（文档规定：2025-11-01 至 2025-11-10）
typedef struct {
    int start_year, start_month, start_day;
    int end_year, end_month, end_day;
} VoteTime;
// 选民信息结构体（含姓名、手机号、密码，文档选2注册需求）
typedef struct {
    char name[MAX_NAME];    // 用户名（无空格）
    char phone[MAX_PHONE];  // 手机号（11位）
    char pwd[MAX_PWD];      // 密码（仅数字+字母，无空格）
    int daily_votes;        // 当日投票次数
    int total_votes;        // 总投票次数
    int is_registered;      // 是否已注册（1=是，0=否）

} Voter;
// 备选对象申请结构体（文档111申请需求）
typedef struct {
    char name[MAX_NAME];    // 申请人姓名
    char phone[MAX_PHONE];  // 申请人手机号
    char resume[MAX_RESUME];// 申请人简历
    int is_pending;         // 是否待审核（1=是，0=否）
} CandidateApply;

// 正式备选对象结构体（文档112投票需求）
typedef struct {
    char name[MAX_NAME];    // 备选对象姓名
    char phone[MAX_PHONE];  // 备选对象手机号
    char resume[MAX_RESUME];// 备选对象简历
    int vote_count;         // 得票数
} Candidate;

void voter_register();

int voter_login();

void apply_candidate(int voter_idx);

void vote_candidate(int voter_idx);

void query_vote_status();

void search_candidate(int voter_idx);

void voter_menu(int voter_idx);

void voter_chgepsw(int voter_idx);

int admin_login();

void modify_vote_time();

void audit_candidate();

void modify_vote_limit();

void admin_query_vote();

void view_register_info();

void delete_voter();

void clear_all_data();

void admin_menu();

void main_menu();




#endif // !APP_H


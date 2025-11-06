#ifndef LAB_H
#define LAB_H


#include "app.h"


int has_space(const char* str);

int is_vote_time_valid();

void clear_input_buffer();

int is_pwd_valid(const char* pwd);

int isLeapYear(int year);

int getDaysInMonth(int year, int month);

int isEndTimeAfterStartTime(int startYear, int startMonth, int startDay,
    int endYear, int endMonth, int endDay);

void save_data();

void load_data();



#endif // !LAB_H


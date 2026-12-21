#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "libs/sqlite/sqlite3.h"

#define INPUT_SIZE 1024
#define DB_PATH_SIZE 260

extern char account[INPUT_SIZE];
extern char password[INPUT_SIZE];
extern bool logged;
extern char accounts_db_path[DB_PATH_SIZE];
extern sqlite3 *accounts_db;

typedef int (*sql_callback)(void* data, int argc, char** argv, char** col_name);

bool sha256(const char *str, char hash[65]);
void password_input(char *out, size_t out_size);
bool read_line(char *buffer, size_t size);
bool read_int(int *value);
bool input_eof(void);
bool input_score(const char *prompt, double *value);
bool exec_sql_checked(sqlite3 *db, const char *sql, sql_callback callback, void *data);

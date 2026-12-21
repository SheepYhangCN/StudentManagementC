#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <windows.h>
#include <bcrypt.h>
#include <conio.h>
#pragma comment(lib, "bcrypt.lib")
#include "libs/sqlite/sqlite3.h"
#include "StudentManagement.h"
#include "Admin.h"
#include "Teacher.h"

char account[INPUT_SIZE] = "";
char password[INPUT_SIZE] = "";
bool logged = false;
char accounts_db_path[DB_PATH_SIZE] = "";
sqlite3 *accounts_db = NULL;
static bool input_reached_eof = false;

// Sha256 generation completely by Qwen AI
bool sha256(const char *str, char hash[65])
{
	BCRYPT_ALG_HANDLE hAlg = NULL;
	BCRYPT_HASH_HANDLE hHash = NULL;
	DWORD hashLen = 32;
	unsigned char digest[32];

	if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0) != 0)
	{
		printf("SHA-256 初始化失败\n");
		return false;
	}
	if (BCryptCreateHash(hAlg, &hHash, NULL, 0, NULL, 0, 0) != 0)
	{
		BCryptCloseAlgorithmProvider(hAlg, 0);
		printf("SHA-256 创建哈希对象失败\n");
		return false;
	}
	if (BCryptHashData(hHash, (PUCHAR)str, (ULONG)strlen(str), 0) != 0 ||
		BCryptFinishHash(hHash, digest, hashLen, 0) != 0)
	{
		BCryptDestroyHash(hHash);
		BCryptCloseAlgorithmProvider(hAlg, 0);
		printf("SHA-256 计算失败\n");
		return false;
	}
	BCryptDestroyHash(hHash);
	BCryptCloseAlgorithmProvider(hAlg, 0);
	for (DWORD i = 0; i < hashLen; i++)
	{
		snprintf(hash + i * 2, 3, "%02x", digest[i]);
	}
	hash[64] = '\0';
	return true;
}

bool read_line(char *buffer, size_t size)
{
	if (buffer == NULL || size == 0)
	{
		return false;
	}
	fflush(stdout);
	if (fgets(buffer, (int)size, stdin) == NULL)
	{
		buffer[0] = '\0';
		input_reached_eof = true;
		return false;
	}
	size_t len = strlen(buffer);
	if (len > 0 && buffer[len - 1] == '\n')
	{
		buffer[--len] = '\0';
		if (len > 0 && buffer[len - 1] == '\r')
		{
			buffer[--len] = '\0';
		}
		return true;
	}
	if (!feof(stdin))
	{
		int chr;
		while ((chr = getchar()) != '\n' && chr != EOF)
		{
		}
		if (chr == EOF)
		{
			input_reached_eof = true;
		}
	}
	return true;
}

bool input_eof(void)
{
	return input_reached_eof;
}

bool read_int(int *value)
{
	char text[64];
	if (!read_line(text, sizeof(text)))
	{
		return false;
	}
	errno = 0;
	char *end = NULL;
	long number = strtol(text, &end, 10);
	if (end == text)
	{
		return false;
	}
	while (*end != '\0' && isspace((unsigned char)*end))
	{
		end++;
	}
	if (*end != '\0' || errno == ERANGE || number < INT_MIN || number > INT_MAX)
	{
		return false;
	}
	*value = (int)number;
	return true;
}

static bool parse_score(const char *text, double *score)
{
	char *end = NULL;
	double value = strtod(text, &end);
	if (end == text)
	{
		return false;
	}
	while (*end != '\0' && isspace((unsigned char)*end))
	{
		end++;
	}
	if (*end != '\0' || !isfinite(value) || value < 0.0 || value > 100.0)
	{
		return false;
	}
	*score = value;
	return true;
}

bool input_score(const char *prompt, double *value)
{
	if (value == NULL)
	{
		return false;
	}
	char text[INPUT_SIZE];
	double score;
	while (true)
	{
		printf("%s", prompt);
		if (!read_line(text, sizeof(text)))
		{
			return false;
		}
		if (parse_score(text, &score))
		{
			*value = score;
			return true;
		}
		printf("成绩必须是0到100之间的数字，请重新输入\n");
	}
}

void password_input(char *out, size_t out_size)
{
	size_t length = 0;
	if (out == NULL || out_size == 0)
	{
		return;
	}
	out[0] = '\0';
	fflush(stdout);
	while (true)
	{
		int chr = _getch();
		if (chr == EOF)
		{
			input_reached_eof = true;
			printf("\n");
			return;
		}
		if (chr == '\r' || chr == '\n')
		{
			break;
		}
		else if (chr == '\b')
		{
			if (length > 0)
			{
				length--;
				out[length] = '\0';
				printf("\b \b");
				fflush(stdout);
			}
		}
		else if (chr == 0 || chr == 224)
		{
			_getch();
		}
		else
		{
			if (length + 1 < out_size)
			{
				out[length++] = (char)chr;
				out[length] = '\0';
				printf("*");
				fflush(stdout);
			}
		}
	}
	printf("\n");
}

bool exec_sql_checked(sqlite3 *db, const char *sql, sql_callback callback, void *data)
{
	char *err = NULL;
	int rc = sqlite3_exec(db, sql, callback, data, &err);
	if (rc != SQLITE_OK)
	{
		printf("错误：%s\n", err ? err : (db ? sqlite3_errmsg(db) : "数据库未打开"));
		sqlite3_free(err);
		return false;
	}
	sqlite3_free(err);
	return true;
}

static int check_account(void* data, int argc, char** argv, char** col_name)
{
	(void)data;
	(void)col_name;
	char hash[65];
	if (argc < 3 || argv[0] == NULL || argv[1] == NULL)
	{
		return 0;
	}
	if (!sha256(password, hash))
	{
		return 0;
	}
	if (strcmp(hash, argv[0]) == 0)
	{
		logged = true;
		printf("欢迎回来，%s%s！\n", argv[2] ? argv[2] : "", strcmp(argv[1], "teacher") == 0 ? " 老师" : "");
		if (strcmp(argv[1], "admin") == 0)
		{
			Admin.main(&Admin);
		}
		else if (strcmp(argv[1], "teacher") == 0)
		{
			Teacher.main(&Teacher);
		}
	}
	else
	{
		printf("账号或密码错误\n");
	}
	return 0;
}

int main(void)
{
	if (GetFullPathNameA("accounts_db.sqlite", DB_PATH_SIZE, accounts_db_path, NULL) == 0 || accounts_db_path[0] == '\0')
	{
		snprintf(accounts_db_path, sizeof(accounts_db_path), "accounts_db.sqlite");
	}
	while (true)
	{
		account[0] = '\0';
		password[0] = '\0';
		logged = false;

		printf("欢迎使用学生管理系统\n请登录账号：");
		if (!read_line(account, sizeof(account)))
		{
			break;
		}
		printf("请输入密码：");
		password_input(password, sizeof(password));
		if (input_eof())
		{
			break;
		}

		if (sqlite3_open(accounts_db_path, &accounts_db) != SQLITE_OK)
		{
			printf("打开数据库失败，错误码：%d，错误详情：%s\n", sqlite3_errcode(accounts_db), accounts_db ? sqlite3_errmsg(accounts_db) : "无法分配数据库连接");
			if (accounts_db)
			{
				sqlite3_close(accounts_db);
				accounts_db = NULL;
			}
			return -1;
		}
		// 从账号获取密码sha256
		char *sql_query = sqlite3_mprintf("SELECT pass, role, name, class FROM accounts WHERE account = %Q;", account);
		if (sql_query == NULL)
		{
			printf("错误：内存不足\n");
			sqlite3_close(accounts_db);
			accounts_db = NULL;
			return -1;
		}
		exec_sql_checked(accounts_db, sql_query, check_account, NULL);
		sqlite3_free(sql_query);
		sqlite3_close(accounts_db);
		accounts_db = NULL;
		if (!logged)
		{
			printf("登录失败\n");
		}
		printf("\n");
	}
	return 0;
}

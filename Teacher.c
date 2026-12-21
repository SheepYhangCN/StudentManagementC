#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "Teacher.h"
#include "Students.h"
#include "StudentManagement.h"

static bool password_checked = false;
static char new_password[INPUT_SIZE] = "";
static char new_name[INPUT_SIZE] = "";

static int check_password(void* data, int argc, char** argv, char** col_name)
{
	(void)data;
	(void)col_name;
	if (argc < 1 || argv[0] == NULL)
	{
		return 0;
	}
	if (strcmp(new_password, argv[0]) == 0)
	{
		char plain[INPUT_SIZE];
		char hash[65];
		password_checked = true;
		new_password[0] = '\0';
		printf("请输入新密码：");
		password_input(plain, sizeof(plain));
		if (input_eof())
		{
			password_checked = false;
			return 0;
		}
		if (sha256(plain, hash))
		{
			snprintf(new_password, sizeof(new_password), "%s", hash);
		}
		else
		{
			password_checked = false;
		}
		printf("\n");
	}
	else
	{
		printf("密码错误\n");
	}
	return 0;
}

static int update_name(void* data, int argc, char** argv, char** col_name)
{
	(void)data;
	(void)col_name;
	if (argc < 1)
	{
		return 0;
	}
	printf("旧名：%s\n", argv[0] ? argv[0] : "");
	printf("新名：%s\n", new_name);
	printf("你确定要修改姓名吗？（y/n）");
	char confirm[INPUT_SIZE];
	if (!read_line(confirm, sizeof(confirm)) || strcmp(confirm, "y") != 0)
	{
		return 0;
	}
	char *sql_query = sqlite3_mprintf("UPDATE accounts SET name = %Q WHERE account = %Q", new_name, account);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return 0;
	}
	if (exec_sql_checked(accounts_db, sql_query, NULL, NULL))
	{
		printf("编辑成功\n");
	}
	sqlite3_free(sql_query);
	return 0;
}

void teacher_main(TeacherModule *self)
{
	(void)self;
	int selected;
	// 教师选单
	while (true)
	{
		printf(" === 教师 选单 === \n");
		printf("[1] 学生数据\n");
		printf("[2] 修改账户信息\n");
		printf("[0] 登出\n");
		if (!read_int(&selected))
		{
			if (input_eof())
			{
				return;
			}
			continue;
		}
		switch (selected)
		{
			default:
				break; // 回到while开头
			case 0:
				return; // 登出
			case 1:
				Teacher.students(&Teacher);
				break;
			case 2:
				Teacher.edit_account(&Teacher);
				break;
		}
		printf("\n");
	}
}

void teacher_students(TeacherModule *self)
{
	(void)self;
	if (!Students.init_classes_db(&Students))
	{
		return;
	}
	Students.menu(&Students, false);
	Students.close_classes_db(&Students);
}

void teacher_edit_account(TeacherModule *self)
{
	(void)self;
	int selected;
	while (true)
	{
		printf(" === 修改账户信息 === \n");
		printf("[1] 修改密码\n");
		printf("[2] 修改姓名\n");
		printf("[0] 返回\n");
		if (!read_int(&selected))
		{
			if (input_eof())
			{
				return;
			}
			continue;
		}
		switch (selected)
		{
			default:
				break; // 回到while开头
			case 0:
				return; // 登出
			case 1:
			{
				char plain[INPUT_SIZE];
				char old_hash[65];
				password_checked = false;
				new_password[0] = '\0';
				printf("请输入原密码：");
				password_input(plain, sizeof(plain));
				if (input_eof())
				{
					return;
				}
				if (!sha256(plain, old_hash))
				{
					break;
				}
				snprintf(new_password, sizeof(new_password), "%s", old_hash);
				char *sql_query = sqlite3_mprintf("SELECT pass FROM accounts WHERE account = %Q;", account);
				if (sql_query == NULL)
				{
					printf("错误：内存不足\n");
					break;
				}
				exec_sql_checked(accounts_db, sql_query, check_password, NULL);
				sqlite3_free(sql_query);
				if (!password_checked)
				{
					break;
				}
				sql_query = sqlite3_mprintf("UPDATE accounts SET pass = %Q WHERE account = %Q", new_password, account);
				if (sql_query == NULL)
				{
					printf("错误：内存不足\n");
					break;
				}
				if (exec_sql_checked(accounts_db, sql_query, NULL, NULL))
				{
					printf("编辑成功\n");
				}
				sqlite3_free(sql_query);
			}
				break;
			case 2:
			{
				new_name[0] = '\0';
				printf("请输入新姓名：");
				if (!read_line(new_name, sizeof(new_name)))
				{
					return;
				}
				char *sql_query = sqlite3_mprintf("SELECT name FROM accounts WHERE account = %Q", account);
				if (sql_query == NULL)
				{
					printf("错误：内存不足\n");
					break;
				}
				exec_sql_checked(accounts_db, sql_query, update_name, NULL);
				sqlite3_free(sql_query);
			}
				break;
		}
		printf("\n");
	}
}

TeacherModule Teacher = {
	teacher_main,
	teacher_students,
	teacher_edit_account
};

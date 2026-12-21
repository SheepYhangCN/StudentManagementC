#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "Admin.h"
#include "Students.h"
#include "StudentManagement.h"

static bool password_checked = false;
static char edit_value[INPUT_SIZE] = "";

static int check_result(void* data, int argc, char** argv, char** col_name)
{
	(void)data;
	(void)col_name;
	if (argc < 3)
	{
		return 0;
	}
	printf("====================\n");
	printf("账户：%s\n", argv[0] ? argv[0] : "");
	if (argv[1])
	{
		printf("姓名：%s\n", argv[1]);
	}
	printf("身份：%s\n", argv[2] ? argv[2] : "");
	if (argc > 3 && argv[3])
	{
		printf("班级：%s\n", argv[3]);
	}
	return 0;
}

static int check_password(void* data, int argc, char** argv, char** col_name)
{
	(void)data;
	(void)col_name;
	if (argc < 1 || argv[0] == NULL)
	{
		return 0;
	}
	if (strcmp(edit_value, argv[0]) == 0)
	{
		char plain[INPUT_SIZE];
		char hash[65];
		password_checked = true;
		edit_value[0] = '\0';
		printf("请输入新密码：");
		password_input(plain, sizeof(plain));
		if (input_eof())
		{
			password_checked = false;
			return 0;
		}
		if (sha256(plain, hash))
		{
			snprintf(edit_value, sizeof(edit_value), "%s", hash);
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

static bool is_account_field(const char *field)
{
	static const char *const available[] = { "pass", "role", "name", "class" };
	for (size_t i = 0; i < sizeof(available) / sizeof(available[0]); i++)
	{
		if (strcmp(field, available[i]) == 0)
		{
			return true;
		}
	}
	return false;
}

void admin_main(AdminModule *self)
{
	(void)self;
	int selected;
	// 管理选单
	while (true)
	{
		printf(" === 管理员 选单 === \n");
		printf("[1] 账户数据\n");
		printf("[2] 学生数据\n");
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
				Admin.accounts(&Admin);
				break;
			case 2:
				Admin.students(&Admin);
				break;
		}
		printf("\n");
	}
}

void admin_accounts(AdminModule *self)
{
	(void)self;
	int selected;
	// 账户选单
	while (true)
	{
		printf(" === 账户数据 === \n");
		printf("[1] 查看账户数据\n");
		printf("[2] 添加账户\n");
		printf("[3] 编辑账户\n");
		printf("[4] 删除账户\n");
		printf("[5] 重置账户密码\n");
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
				return; // 返回上一选单
			case 1:
			{
				while (true)
				{
					char *where = NULL;
					// 查看账户数据选单
					printf(" === 查看账户数据 === \n");
					printf("[1] 查看所有\n");
					printf("[2] 筛选身份\n");
					printf("[3] 筛选班级\n");
					printf("[4] 搜索账户\n");
					printf("[5] 搜索姓名\n");
					printf("[0] 返回\n");
					if (!read_int(&selected))
					{
						if (input_eof())
						{
							return;
						}
						continue;
					}
					if (selected == 0)
					{
						break; // 返回上一选单
					}
					else if (selected == 1)
					{
						where = NULL;
					}
					else if (selected >= 2 && selected <= 5)
					{
						char filter[INPUT_SIZE];
						if (selected == 2)
						{
							printf("输入你想筛选的身份：");
						}
						else if (selected == 3)
						{
							printf("输入你想筛选的班级：");
						}
						else if (selected == 4)
						{
							printf("输入你想搜索的账户：");
						}
						else
						{
							printf("输入你想搜索的姓名：");
						}
						if (!read_line(filter, sizeof(filter)))
						{
							return;
						}
						if (selected == 2)
						{
							where = sqlite3_mprintf("WHERE role = %Q", filter);
						}
						else if (selected == 3)
						{
							where = sqlite3_mprintf("WHERE class = %Q", filter);
						}
						else if (selected == 4)
						{
							where = sqlite3_mprintf("WHERE account = %Q", filter);
						}
						else
						{
							where = sqlite3_mprintf("WHERE name = %Q", filter);
						}
						if (where == NULL)
						{
							printf("错误：内存不足\n");
							continue;
						}
					}
					else
					{
						continue; // 回到while开头
					}
					char *sql_query = sqlite3_mprintf("SELECT account, name, role, class FROM accounts %s", where ? where : "");
					sqlite3_free(where);
					if (sql_query == NULL)
					{
						printf("错误：内存不足\n");
						continue;
					}
					exec_sql_checked(accounts_db, sql_query, check_result, NULL);
					sqlite3_free(sql_query);
					while (true)
					{
						printf(" === 请选择你想进行的操作 === \n");
						printf("[1] 添加账户\n");
						printf("[2] 编辑账户\n");
						printf("[3] 删除账户\n");
						printf("[4] 重置账户密码\n");
						printf("[0] 返回\n");
						if (!read_int(&selected))
						{
							if (input_eof())
							{
								return;
							}
							continue;
						}
						if (selected == 0)
						{
							break;
						}
						else if (selected == 1)
						{
							Admin.add_account(&Admin);
						}
						else if (selected == 2)
						{
							Admin.edit_account(&Admin);
						}
						else if (selected == 3)
						{
							Admin.delete_account(&Admin);
						}
						else if (selected == 4)
						{
							Admin.reset_password(&Admin);
						}
						else
						{
							continue; // 回到while开头
						}
					}
				}
			}
				break;
			case 2:
				Admin.add_account(&Admin);
				break;
			case 3:
				Admin.edit_account(&Admin);
				break;
			case 4:
				Admin.delete_account(&Admin);
				break;
			case 5:
				Admin.reset_password(&Admin);
				break;
		}
		printf("\n");
	}
}

void admin_add_account(AdminModule *self)
{
	(void)self;
	// 账户名
	char new_account[INPUT_SIZE];
	while (true)
	{
		printf("添加账户：");
		if (!read_line(new_account, sizeof(new_account)))
		{
			return;
		}
		if (new_account[0] != '\0')
		{
			break;
		}
		printf("账户名不能为空，请重新输入\n");
	}
	// 密码
	char plain[INPUT_SIZE];
	char hash[65];
	printf("设置密码：");
	password_input(plain, sizeof(plain));
	if (input_eof())
	{
		return;
	}
	if (!sha256(plain, hash))
	{
		return;
	}
	printf("\n");
	// 身份
	char role[INPUT_SIZE];
	printf("设置身份（admin / teacher）：");
	if (!read_line(role, sizeof(role)))
	{
		return;
	}
	// 姓名
	char name[INPUT_SIZE];
	printf("设置姓名：");
	if (!read_line(name, sizeof(name)))
	{
		return;
	}
	// 班级
	char class_name[INPUT_SIZE];
	printf("设置班级：");
	if (!read_line(class_name, sizeof(class_name)))
	{
		return;
	}
	sqlite3_str *query = sqlite3_str_new(NULL);
	if (query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	sqlite3_str_appendf(query, "INSERT INTO accounts(account, pass, role%s%s) VALUES (%Q, %Q, %Q",
		name[0] == '\0' ? "" : ", name",
		class_name[0] == '\0' ? "" : ", class",
		new_account, hash, role);
	if (name[0] != '\0')
	{
		sqlite3_str_appendf(query, ", %Q", name);
	}
	if (class_name[0] != '\0')
	{
		sqlite3_str_appendf(query, ", %Q", class_name);
	}
	sqlite3_str_appendf(query, ");");
	char *sql_query = sqlite3_str_finish(query);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	if (exec_sql_checked(accounts_db, sql_query, NULL, NULL))
	{
		printf("添加成功\n");
	}
	sqlite3_free(sql_query);
}

void admin_edit_account(AdminModule *self)
{
	(void)self;
	char target[INPUT_SIZE];
	printf("你想编辑的账户：");
	if (!read_line(target, sizeof(target)))
	{
		return;
	}
	// 查询信息并确认
	char *sql_query = sqlite3_mprintf("SELECT account, name, role, class FROM accounts WHERE account = %Q", target);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	exec_sql_checked(accounts_db, sql_query, check_result, NULL);
	sqlite3_free(sql_query);
	printf("你确定要编辑以上账户吗？（y/n）");
	char confirm[INPUT_SIZE];
	if (!read_line(confirm, sizeof(confirm)) || strcmp(confirm, "y") != 0)
	{
		return;
	}
	// 编辑操作
	sqlite3_str *query = sqlite3_str_new(NULL);
	if (query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	sqlite3_str_appendf(query, "UPDATE accounts SET ");
	bool any_change = false;
	while (true)
	{
		// 数据
		char edit[INPUT_SIZE];
		printf("请输入要修改的数据（pass, role, name, class），直接回车以开始修改：");
		if (!read_line(edit, sizeof(edit)))
		{
			char *unused = sqlite3_str_finish(query);
			sqlite3_free(unused);
			return;
		}
		if (edit[0] == '\0')
		{
			break;
		}
		if (!is_account_field(edit))
		{
			continue;
		}
		// 内容
		if (strcmp(edit, "pass") == 0)
		{
			// 密码
			char plain[INPUT_SIZE];
			char old_hash[65];
			password_checked = false;
			edit_value[0] = '\0';
			printf("请输入原密码：");
			password_input(plain, sizeof(plain));
			if (input_eof())
			{
				char *unused = sqlite3_str_finish(query);
				sqlite3_free(unused);
				return;
			}
			if (!sha256(plain, old_hash))
			{
				continue;
			}
			snprintf(edit_value, sizeof(edit_value), "%s", old_hash);
			char *select_pass = sqlite3_mprintf("SELECT pass FROM accounts WHERE account = %Q;", target);
			if (select_pass == NULL)
			{
				printf("错误：内存不足\n");
				continue;
			}
			exec_sql_checked(accounts_db, select_pass, check_password, NULL);
			sqlite3_free(select_pass);
			if (!password_checked)
			{
				continue;
			}
			if (any_change)
			{
				sqlite3_str_appendf(query, ", ");
			}
			sqlite3_str_appendf(query, "pass = %Q", edit_value);
			any_change = true;
		}
		else
		{
			// 非密码
			char value[INPUT_SIZE];
			printf("请输入要修改为的值：");
			if (!read_line(value, sizeof(value)))
			{
				char *unused = sqlite3_str_finish(query);
				sqlite3_free(unused);
				return;
			}
			if (any_change)
			{
				sqlite3_str_appendf(query, ", ");
			}
			sqlite3_str_appendf(query, "%s = %Q", edit, value);
			any_change = true;
		}
	}
	if (!any_change)
	{
		char *unused = sqlite3_str_finish(query);
		sqlite3_free(unused);
		return;
	}
	sqlite3_str_appendf(query, " WHERE account = %Q", target);
	sql_query = sqlite3_str_finish(query);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	if (exec_sql_checked(accounts_db, sql_query, NULL, NULL))
	{
		printf("编辑成功\n");
	}
	sqlite3_free(sql_query);
}

void admin_delete_account(AdminModule *self)
{
	(void)self;
	char target[INPUT_SIZE];
	printf("你想删除的账户：");
	if (!read_line(target, sizeof(target)))
	{
		return;
	}
	// 查询信息并确认
	char *sql_query = sqlite3_mprintf("SELECT account, name, role, class FROM accounts WHERE account = %Q", target);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	exec_sql_checked(accounts_db, sql_query, check_result, NULL);
	sqlite3_free(sql_query);
	printf("你确定要删除以上账户吗？（yes/no）");
	char confirm[INPUT_SIZE];
	if (!read_line(confirm, sizeof(confirm)) || strcmp(confirm, "yes") != 0)
	{
		return;
	}
	// 删除操作
	sql_query = sqlite3_mprintf("DELETE FROM accounts WHERE account = %Q", target);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	if (exec_sql_checked(accounts_db, sql_query, NULL, NULL))
	{
		printf("删除成功\n");
	}
	sqlite3_free(sql_query);
}

void admin_reset_password(AdminModule *self)
{
	(void)self;
	char target[INPUT_SIZE];
	char empty_hash[65];
	printf("你想重置密码的账户：");
	if (!read_line(target, sizeof(target)))
	{
		return;
	}
	// 查询信息并确认
	char *sql_query = sqlite3_mprintf("SELECT account, name, role, class FROM accounts WHERE account = %Q", target);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	exec_sql_checked(accounts_db, sql_query, check_result, NULL);
	sqlite3_free(sql_query);
	printf("你确定要重置以上账户的密码吗？（yes/no）");
	char confirm[INPUT_SIZE];
	if (!read_line(confirm, sizeof(confirm)) || strcmp(confirm, "yes") != 0)
	{
		return;
	}
	// 操作
	if (!sha256("", empty_hash))
	{
		return;
	}
	sql_query = sqlite3_mprintf("UPDATE accounts SET pass = %Q WHERE account = %Q", empty_hash, target);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	if (exec_sql_checked(accounts_db, sql_query, NULL, NULL))
	{
		printf("重置完成，使用空白密码可重新登录账户\n请尽快登录账户手动设置新密码\n");
	}
	sqlite3_free(sql_query);
}

void admin_students(AdminModule *self)
{
	(void)self;
	if (!Students.init_classes_db(&Students))
	{
		return;
	}
	Students.menu(&Students, true);
	Students.close_classes_db(&Students);
}

AdminModule Admin = {
	admin_main,
	admin_accounts,
	admin_students,
	admin_add_account,
	admin_edit_account,
	admin_delete_account,
	admin_reset_password
};

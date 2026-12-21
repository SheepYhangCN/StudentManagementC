#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <stdarg.h>
#include "libs/sqlite/sqlite3.h"
#include "Students.h"
#include "StudentManagement.h"

#define TABLE_NAME_SIZE 128
#define CHECK_RESULT_OUTPUT_SIZE 4096
#define STUDENT_COLUMNS "num, name, gender, birthday, student_id, chinese, math, english, total"
#define MAX_CLASS_NUMBER 99

static sqlite3 *classes_db = NULL;
static char check_result_output[CHECK_RESULT_OUTPUT_SIZE] = "";
static char current_student_table[TABLE_NAME_SIZE] = "";

typedef struct ClassTableList
{
	char **names;
	int count;
	int capacity;
} ClassTableList;

static bool parse_class_suffix(const char *suffix, int *number)
{
	if (suffix == NULL || suffix[0] == '\0' || number == NULL)
	{
		return false;
	}
	int value = 0;
	for (const unsigned char *p = (const unsigned char *)suffix; *p != '\0'; p++)
	{
		if (!isdigit(*p))
		{
			return false;
		}
		value = value * 10 + (*p - '0');
		if (value > MAX_CLASS_NUMBER)
		{
			return false;
		}
	}
	if (value == 0)
	{
		return false;
	}
	*number = value;
	return true;
}

static bool is_class_table_name(const char *name)
{
	if (name == NULL || strncmp(name, "class", 5) != 0)
	{
		return false;
	}
	int number;
	if (!parse_class_suffix(name + 5, &number))
	{
		return false;
	}
	char canonical[16];
	snprintf(canonical, sizeof(canonical), "class%d", number);
	return strcmp(name, canonical) == 0;
}

static int class_number(const char *table)
{
	return (int)strtol(table + 5, NULL, 10);
}

static void free_class_table_list(ClassTableList *list)
{
	for (int i = 0; i < list->count; i++)
	{
		sqlite3_free(list->names[i]);
	}
	free(list->names);
	list->names = NULL;
	list->count = 0;
	list->capacity = 0;
}

static int collect_class_table(void *data, int argc, char **argv, char **col_name)
{
	(void)col_name;
	if (argc < 1 || argv[0] == NULL || !is_class_table_name(argv[0]))
	{
		return 0;
	}
	ClassTableList *list = (ClassTableList *)data;
	if (list->count == list->capacity)
	{
		int new_capacity = list->capacity == 0 ? 8 : list->capacity * 2;
		char **new_names = (char **)realloc(list->names, sizeof(char *) * (size_t)new_capacity);
		if (new_names == NULL)
		{
			return 1;
		}
		list->names = new_names;
		list->capacity = new_capacity;
	}
	char *copy = sqlite3_mprintf("%s", argv[0]);
	if (copy == NULL)
	{
		return 1;
	}
	list->names[list->count++] = copy;
	return 0;
}

static bool collect_class_tables(ClassTableList *list)
{
	memset(list, 0, sizeof(*list));
	const char *sql = "SELECT name FROM sqlite_master WHERE type = 'table' AND name GLOB 'class[0-9]*' ORDER BY CAST(substr(name, 6) AS INTEGER) ASC, name ASC";
	if (!exec_sql_checked(classes_db, sql, collect_class_table, list))
	{
		free_class_table_list(list);
		return false;
	}
	return true;
}

static bool get_table_name(char *out, size_t out_size)
{
	char input[INPUT_SIZE];
	printf("请输入班级：");
	if (!read_line(input, sizeof(input)))
	{
		return false;
	}
	const char *suffix = input;
	if (strncmp(input, "class", 5) == 0)
	{
		suffix = input + 5;
	}
	int class_num;
	if (!parse_class_suffix(suffix, &class_num))
	{
		printf("班级格式错误\n");
		return false;
	}
	snprintf(out, out_size, "class%d", class_num);
	return true;
}

static void format_student_id(const char *table, int num, char *out, size_t out_size)
{
	int class_num = (int)strtol(table + 5, NULL, 10);
	snprintf(out, out_size, "%02d%02d", class_num, num);
}

static bool class_table_from_student_id(const char *student_id, char *out, size_t out_size)
{
	if (student_id == NULL || strlen(student_id) < 2)
	{
		return false;
	}
	for (const unsigned char *p = (const unsigned char *)student_id; *p != '\0'; p++)
	{
		if (!isdigit(*p))
		{
			return false;
		}
	}
	int class_num = (student_id[0] - '0') * 10 + (student_id[1] - '0');
	if (class_num == 0)
	{
		return false;
	}
	snprintf(out, out_size, "class%d", class_num);
	return true;
}

static void append_output(const char *format, ...)
{
	size_t length = strlen(check_result_output);
	if (length >= sizeof(check_result_output) - 1)
	{
		return;
	}
	va_list args;
	va_start(args, format);
	vsnprintf(check_result_output + length, sizeof(check_result_output) - length, format, args);
	va_end(args);
}

static double score_from_text(const char *text)
{
	if (text == NULL)
	{
		return 0.0;
	}
	return strtod(text, NULL);
}

static void sql_double(double value, char out[64])
{
	snprintf(out, 64, "%.17g", value);
}

static void print_student_record(const char *class_name, char **argv, int argc, int offset)
{
	if (argc < offset + 9)
	{
		return;
	}
	printf("====================\n");
	if (class_name != NULL && class_name[0] != '\0')
	{
		printf("班级：%s\n", class_name);
	}
	printf("学号：%s\n", argv[offset] ? argv[offset] : "");
	if (argv[offset + 4])
	{
		printf("完整学号：%s\n", argv[offset + 4]);
	}
	printf("姓名：%s\n", argv[offset + 1] ? argv[offset + 1] : "");
	printf("性别：%s\n", argv[offset + 2] ? argv[offset + 2] : "");
	if (argv[offset + 3])
	{
		printf("出生日期：%s\n", argv[offset + 3]);
	}
	printf("语文成绩：%.1f\n", score_from_text(argv[offset + 5]));
	printf("数学成绩：%.1f\n", score_from_text(argv[offset + 6]));
	printf("英语成绩：%.1f\n", score_from_text(argv[offset + 7]));
	printf("总分：%.1f\n", score_from_text(argv[offset + 8]));
}

static int print_student(void *data, int argc, char **argv, char **col_name)
{
	(void)col_name;
	const char *table = data ? (const char *)data : current_student_table;
	const char *class_name = strncmp(table, "class", 5) == 0 ? table + 5 : table;
	print_student_record(class_name, argv, argc, 0);
	return 0;
}

static int print_student_global(void *data, int argc, char **argv, char **col_name)
{
	(void)data;
	(void)col_name;
	const char *class_name = argc > 0 ? argv[0] : "";
	print_student_record(class_name, argv, argc, 1);
	return 0;
}

static int collect_student(void *data, int argc, char **argv, char **col_name)
{
	(void)data;
	(void)col_name;
	if (argc < 9)
	{
		return 0;
	}
	append_output("学号：%s  ", argv[0] ? argv[0] : "");
	if (argv[4])
	{
		append_output("完整学号：%s  ", argv[4]);
	}
	append_output("姓名：%s  性别：%s  ", argv[1] ? argv[1] : "", argv[2] ? argv[2] : "");
	if (argv[3])
	{
		append_output("出生日期：%s  ", argv[3]);
	}
	append_output("语文成绩：%.1f  数学成绩：%.1f  英语成绩：%.1f  总分：%.1f",
		score_from_text(argv[5]), score_from_text(argv[6]), score_from_text(argv[7]), score_from_text(argv[8]));
	return 0;
}

static char *student_select_sql(const char *table, const char *where_clause, const char *order_clause)
{
	sqlite3_str *query = sqlite3_str_new(NULL);
	if (query == NULL)
	{
		return NULL;
	}
	sqlite3_str_appendf(query, "SELECT %s FROM \"%s\"", STUDENT_COLUMNS, table);
	if (where_clause != NULL && where_clause[0] != '\0')
	{
		sqlite3_str_appendf(query, " %s", where_clause);
	}
	if (order_clause != NULL && order_clause[0] != '\0')
	{
		sqlite3_str_appendf(query, " %s", order_clause);
	}
	return sqlite3_str_finish(query);
}

static bool execute_student_class_query(const char *table, const char *where_clause, const char *order_clause)
{
	char *sql = student_select_sql(table, where_clause, order_clause);
	if (sql == NULL)
	{
		printf("错误：内存不足\n");
		return false;
	}
	bool ok = exec_sql_checked(classes_db, sql, print_student, (void *)table);
	sqlite3_free(sql);
	return ok;
}

static bool is_score_field(const char *field)
{
	return strcmp(field, "chinese") == 0 || strcmp(field, "math") == 0 || strcmp(field, "english") == 0;
}

static bool is_student_field(const char *field)
{
	static const char *const available[] = { "name", "gender", "birthday", "chinese", "math", "english" };
	for (size_t i = 0; i < sizeof(available) / sizeof(available[0]); i++)
	{
		if (strcmp(field, available[i]) == 0)
		{
			return true;
		}
	}
	return false;
}

bool students_init_classes_db(StudentsModule *self)
{
	(void)self;
	if (sqlite3_open("classes_db.sqlite", &classes_db) != SQLITE_OK)
	{
		printf("打开学生数据库失败：%s\n", classes_db ? sqlite3_errmsg(classes_db) : "无法分配数据库连接");
		if (classes_db)
		{
			sqlite3_close(classes_db);
			classes_db = NULL;
		}
		return false;
	}
	return true;
}

void students_close_classes_db(StudentsModule *self)
{
	(void)self;
	if (classes_db)
	{
		sqlite3_close(classes_db);
		classes_db = NULL;
	}
}

void students_menu(StudentsModule *self, bool is_admin)
{
	if (is_admin)
	{
		self->admin_menu(self);
	}
	else
	{
		self->teacher_menu(self);
	}
}

void students_admin_menu(StudentsModule *self)
{
	int selected;
	// 学生选单
	while (true)
	{
		printf(" === 学生数据 === \n");
		printf("[1] 查看学生数据\n");
		printf("[2] 添加学生\n");
		printf("[3] 编辑学生\n");
		printf("[4] 删除学生\n");
		printf("[5] 按总成绩排序（全部班级）\n");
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
				self->view_menu(self);
				break;
			case 2:
				self->add_student(self);
				break;
			case 3:
				self->edit_menu(self);
				break;
			case 4:
				self->delete_menu(self);
				break;
			case 5:
				self->sort_all_by_total(self);
				break;
		}
		printf("\n");
	}
}

void students_teacher_menu(StudentsModule *self)
{
	int selected;
	// 学生选单
	while (true)
	{
		printf(" === 学生数据 === \n");
		printf("[1] 查看学生数据\n");
		printf("[2] 编辑学生\n");
		printf("[3] 按总成绩排序（全部班级）\n");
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
				self->view_menu(self);
				break;
			case 2:
				self->edit_menu(self);
				break;
			case 3:
				self->sort_all_by_total(self);
				break;
		}
		printf("\n");
	}
}

void students_view_menu(StudentsModule *self)
{
	int selected;
	while (true)
	{
		printf(" === 查看学生数据 === \n");
		printf("[1] 按班级筛选\n");
		printf("[2] 搜索完整学号\n");
		printf("[3] 查看全部班级\n");
		printf("[4] 按姓名搜索（全部班级）\n");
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
				self->view_by_class(self);
				break;
			case 2:
				self->view_studentid(self);
				break;
			case 3:
				self->view_all_classes(self);
				break;
			case 4:
				self->view_by_name_all_classes(self);
				break;
		}
		printf("\n");
	}
}

void students_view_by_class(StudentsModule *self)
{
	char table[TABLE_NAME_SIZE];
	if (!get_table_name(table, sizeof(table)))
	{
		return;
	}
	snprintf(current_student_table, sizeof(current_student_table), "%s", table);
	int selected;
	while (true)
	{
		printf(" === 查看学生数据 === \n");
		printf("[1] 查看所有\n");
		printf("[2] 搜索学号\n");
		printf("[3] 搜索姓名\n");
		printf("[4] 按总成绩排序\n");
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
		if (selected == 1)
		{
			execute_student_class_query(table, NULL, NULL);
			printf("====================\n");
		}
		else if (selected == 2)
		{
			char num[INPUT_SIZE];
			printf("输入你想搜索的学号：");
			if (!read_line(num, sizeof(num)))
			{
				return;
			}
			char *where = sqlite3_mprintf("WHERE num = %Q", num);
			if (where == NULL)
			{
				printf("错误：内存不足\n");
				continue;
			}
			execute_student_class_query(table, where, NULL);
			sqlite3_free(where);
			printf("====================\n");
		}
		else if (selected == 3)
		{
			char name[INPUT_SIZE];
			printf("输入你想搜索的姓名：");
			if (!read_line(name, sizeof(name)))
			{
				return;
			}
			char *where = sqlite3_mprintf("WHERE name = %Q", name);
			if (where == NULL)
			{
				printf("错误：内存不足\n");
				continue;
			}
			execute_student_class_query(table, where, NULL);
			sqlite3_free(where);
			printf("====================\n");
		}
		else if (selected == 4)
		{
			self->sort_class_by_total(self, table);
		}
		else
		{
			continue; // 回到while开头
		}
	}
}

void students_view_studentid(StudentsModule *self)
{
	(void)self;
	char student_id[INPUT_SIZE];
	printf("输入完整学号：");
	if (!read_line(student_id, sizeof(student_id)))
	{
		return;
	}
	char table[TABLE_NAME_SIZE];
	if (!class_table_from_student_id(student_id, table, sizeof(table)))
	{
		printf("学号格式错误\n");
		return;
	}
	snprintf(current_student_table, sizeof(current_student_table), "%s", table);
	char *where = sqlite3_mprintf("WHERE student_id = %Q", student_id);
	if (where == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	execute_student_class_query(table, where, NULL);
	sqlite3_free(where);
	printf("====================\n");
}

void students_view_all_classes(StudentsModule *self)
{
	(void)self;
	ClassTableList list;
	if (!collect_class_tables(&list))
	{
		return;
	}
	for (int i = 0; i < list.count; i++)
	{
		execute_student_class_query(list.names[i], NULL, "ORDER BY num ASC");
	}
	free_class_table_list(&list);
	printf("====================\n");
}

void students_view_by_name_all_classes(StudentsModule *self)
{
	(void)self;
	char name[INPUT_SIZE];
	printf("输入你想搜索的姓名：");
	if (!read_line(name, sizeof(name)))
	{
		return;
	}
	ClassTableList list;
	if (!collect_class_tables(&list))
	{
		return;
	}
	for (int i = 0; i < list.count; i++)
	{
		char *where = sqlite3_mprintf("WHERE name = %Q", name);
		if (where == NULL)
		{
			printf("错误：内存不足\n");
			continue;
		}
		execute_student_class_query(list.names[i], where, "ORDER BY num ASC");
		sqlite3_free(where);
	}
	free_class_table_list(&list);
	printf("====================\n");
}

void students_edit_menu(StudentsModule *self)
{
	int selected;
	while (true)
	{
		printf(" === 编辑学生 === \n");
		printf("[1] 按班级筛选\n");
		printf("[2] 搜索完整学号\n");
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
				self->edit_student_by_class(self);
				break;
			case 2:
				self->edit_student_studentid(self);
				break;
		}
		printf("\n");
	}
}

void students_edit_student_by_class(StudentsModule *self)
{
	char table[TABLE_NAME_SIZE];
	if (!get_table_name(table, sizeof(table)))
	{
		return;
	}
	snprintf(current_student_table, sizeof(current_student_table), "%s", table);
	int num;
	printf("学号：");
	if (!read_int(&num))
	{
		if (input_eof())
		{
			return;
		}
		printf("请输入有效的数字\n");
		return;
	}
	char student_id[TABLE_NAME_SIZE];
	format_student_id(table, num, student_id, sizeof(student_id));
	self->edit_student(self, table, student_id);
}

void students_edit_student_studentid(StudentsModule *self)
{
	char student_id[INPUT_SIZE];
	printf("输入完整学号：");
	if (!read_line(student_id, sizeof(student_id)))
	{
		return;
	}
	char table[TABLE_NAME_SIZE];
	if (!class_table_from_student_id(student_id, table, sizeof(table)))
	{
		printf("学号格式错误\n");
		return;
	}
	snprintf(current_student_table, sizeof(current_student_table), "%s", table);
	self->edit_student(self, table, student_id);
}

void students_delete_menu(StudentsModule *self)
{
	int selected;
	while (true)
	{
		printf(" === 删除学生 === \n");
		printf("[1] 按班级筛选\n");
		printf("[2] 搜索完整学号\n");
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
				self->delete_student_by_class(self);
				break;
			case 2:
				self->delete_student_studentid(self);
				break;
		}
		printf("\n");
	}
}

void students_delete_student_by_class(StudentsModule *self)
{
	char table[TABLE_NAME_SIZE];
	if (!get_table_name(table, sizeof(table)))
	{
		return;
	}
	snprintf(current_student_table, sizeof(current_student_table), "%s", table);
	int num;
	printf("学号：");
	if (!read_int(&num))
	{
		if (input_eof())
		{
			return;
		}
		printf("请输入有效的数字\n");
		return;
	}
	char student_id[TABLE_NAME_SIZE];
	format_student_id(table, num, student_id, sizeof(student_id));
	self->delete_student(self, table, student_id);
}

void students_delete_student_studentid(StudentsModule *self)
{
	char student_id[INPUT_SIZE];
	printf("输入完整学号：");
	if (!read_line(student_id, sizeof(student_id)))
	{
		return;
	}
	char table[TABLE_NAME_SIZE];
	if (!class_table_from_student_id(student_id, table, sizeof(table)))
	{
		printf("学号格式错误\n");
		return;
	}
	snprintf(current_student_table, sizeof(current_student_table), "%s", table);
	self->delete_student(self, table, student_id);
}

void students_add_student(StudentsModule *self)
{
	(void)self;
	char table[TABLE_NAME_SIZE];
	if (!get_table_name(table, sizeof(table)))
	{
		return;
	}
	// 姓名
	char name[INPUT_SIZE];
	printf("姓名：");
	if (!read_line(name, sizeof(name)))
	{
		return;
	}
	// 性别
	char gender[INPUT_SIZE];
	printf("性别：");
	if (!read_line(gender, sizeof(gender)))
	{
		return;
	}
	// 出生日期
	char birthday[INPUT_SIZE];
	printf("出生日期（YYYY-MM-DD）：");
	if (!read_line(birthday, sizeof(birthday)))
	{
		return;
	}
	// 成绩
	double chinese;
	double math;
	double english;
	if (!input_score("语文成绩：", &chinese))
	{
		return;
	}
	if (!input_score("数学成绩：", &math))
	{
		return;
	}
	if (!input_score("英语成绩：", &english))
	{
		return;
	}
	char chinese_sql[64];
	char math_sql[64];
	char english_sql[64];
	sql_double(chinese, chinese_sql);
	sql_double(math, math_sql);
	sql_double(english, english_sql);
	// 插入获取num
	sqlite3_str *query = sqlite3_str_new(NULL);
	if (query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	sqlite3_str_appendf(query,
		"INSERT INTO \"%s\"(name, gender, birthday, student_id, chinese, math, english) VALUES (%Q, %Q, %Q, '0000', %s, %s, %s);",
		table, name, gender, birthday, chinese_sql, math_sql, english_sql);
	char *sql_query = sqlite3_str_finish(query);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	if (!exec_sql_checked(classes_db, sql_query, NULL, NULL))
	{
		sqlite3_free(sql_query);
		return;
	}
	sqlite3_free(sql_query);
	int num = (int)sqlite3_last_insert_rowid(classes_db);
	char student_id[TABLE_NAME_SIZE];
	format_student_id(table, num, student_id, sizeof(student_id));
	sql_query = sqlite3_mprintf("UPDATE \"%s\" SET student_id = %Q, num = %d WHERE rowid = %d", table, student_id, num, num);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	if (exec_sql_checked(classes_db, sql_query, NULL, NULL))
	{
		printf("添加成功\n");
		printf("完整学号：%s\n", student_id);
	}
	sqlite3_free(sql_query);
}

void students_edit_student(StudentsModule *self, const char *table, const char *student_id)
{
	(void)self;
	// 查询信息并确认
	char *where = sqlite3_mprintf("WHERE student_id = %Q", student_id);
	if (where == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	char *sql_query = student_select_sql(table, where, NULL);
	sqlite3_free(where);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	check_result_output[0] = '\0';
	exec_sql_checked(classes_db, sql_query, collect_student, NULL);
	sqlite3_free(sql_query);
	if (check_result_output[0] == '\0')
	{
		printf("未找到该学生\n");
		return;
	}
	printf("%s\n", check_result_output);
	// 确认
	char confirm[INPUT_SIZE];
	printf("你确定要编辑以上学生吗？（y/n）");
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
	sqlite3_str_appendf(query, "UPDATE \"%s\" SET ", table);
	bool any_change = false;
	while (true)
	{
		// 数据
		char edit[INPUT_SIZE];
		printf("请输入要修改的数据（name, gender, birthday, chinese, math, english），直接回车以开始修改：");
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
		if (!is_student_field(edit))
		{
			continue;
		}
		// 内容
		char prompt[INPUT_SIZE];
		snprintf(prompt, sizeof(prompt), "请输入新的%s：", edit);
		if (is_score_field(edit))
		{
			double score;
			if (!input_score(prompt, &score))
			{
				char *unused = sqlite3_str_finish(query);
				sqlite3_free(unused);
				return;
			}
			char score_sql[64];
			sql_double(score, score_sql);
			if (any_change)
			{
				sqlite3_str_appendf(query, ", ");
			}
			sqlite3_str_appendf(query, "%s = %s", edit, score_sql);
			any_change = true;
		}
		else
		{
			char value[INPUT_SIZE];
			printf("%s", prompt);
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
	sqlite3_str_appendf(query, " WHERE student_id = %Q", student_id);
	sql_query = sqlite3_str_finish(query);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	if (exec_sql_checked(classes_db, sql_query, NULL, NULL))
	{
		printf("编辑成功\n");
	}
	sqlite3_free(sql_query);
}

void students_delete_student(StudentsModule *self, const char *table, const char *student_id)
{
	(void)self;
	// 查询信息并确认
	char *where = sqlite3_mprintf("WHERE student_id = %Q", student_id);
	if (where == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	char *sql_query = student_select_sql(table, where, NULL);
	sqlite3_free(where);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	check_result_output[0] = '\0';
	exec_sql_checked(classes_db, sql_query, collect_student, NULL);
	sqlite3_free(sql_query);
	if (check_result_output[0] == '\0')
	{
		printf("未找到该学生\n");
		return;
	}
	printf("%s\n", check_result_output);
	char confirm[INPUT_SIZE];
	printf("你确定要删除以上学生吗？（y/n）");
	if (!read_line(confirm, sizeof(confirm)) || strcmp(confirm, "y") != 0)
	{
		return;
	}
	// 删除操作
	sql_query = sqlite3_mprintf("DELETE FROM \"%s\" WHERE student_id = %Q", table, student_id);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	if (exec_sql_checked(classes_db, sql_query, NULL, NULL))
	{
		printf("删除成功\n");
	}
	sqlite3_free(sql_query);
}

void students_sort_class_by_total(StudentsModule *self, const char *table)
{
	(void)self;
	if (!is_class_table_name(table))
	{
		printf("班级格式错误\n");
		return;
	}
	snprintf(current_student_table, sizeof(current_student_table), "%s", table);
	execute_student_class_query(table, NULL, "ORDER BY total DESC, num ASC");
	printf("====================\n");
}

void students_sort_all_by_total(StudentsModule *self)
{
	(void)self;
	ClassTableList list;
	if (!collect_class_tables(&list))
	{
		return;
	}
	if (list.count == 0)
	{
		printf("未找到学生数据\n");
		free_class_table_list(&list);
		return;
	}
	sqlite3_str *query = sqlite3_str_new(NULL);
	if (query == NULL)
	{
		printf("错误：内存不足\n");
		free_class_table_list(&list);
		return;
	}
	for (int i = 0; i < list.count; i++)
	{
		if (i > 0)
		{
			sqlite3_str_appendf(query, " UNION ALL ");
		}
		sqlite3_str_appendf(query, "SELECT %d AS class_num, %s FROM \"%s\"",
			class_number(list.names[i]), STUDENT_COLUMNS, list.names[i]);
	}
	sqlite3_str_appendf(query, " ORDER BY total DESC, class_num ASC, num ASC");
	char *sql_query = sqlite3_str_finish(query);
	free_class_table_list(&list);
	if (sql_query == NULL)
	{
		printf("错误：内存不足\n");
		return;
	}
	exec_sql_checked(classes_db, sql_query, print_student_global, NULL);
	sqlite3_free(sql_query);
	printf("====================\n");
}

StudentsModule Students = {
	students_init_classes_db,
	students_close_classes_db,
	students_menu,
	students_admin_menu,
	students_teacher_menu,
	students_view_menu,
	students_view_by_class,
	students_view_studentid,
	students_view_all_classes,
	students_view_by_name_all_classes,
	students_edit_menu,
	students_edit_student_by_class,
	students_edit_student_studentid,
	students_delete_menu,
	students_delete_student_by_class,
	students_delete_student_studentid,
	students_add_student,
	students_edit_student,
	students_delete_student,
	students_sort_class_by_total,
	students_sort_all_by_total
};

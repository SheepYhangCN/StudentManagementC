#pragma once

#include <stdbool.h>

typedef struct StudentsModule StudentsModule;

struct StudentsModule
{
	bool (*init_classes_db)(StudentsModule *self);
	void (*close_classes_db)(StudentsModule *self);

	void (*menu)(StudentsModule *self, bool is_admin);
	void (*admin_menu)(StudentsModule *self);
	void (*teacher_menu)(StudentsModule *self);

	void (*view_menu)(StudentsModule *self);
	void (*view_by_class)(StudentsModule *self);
	void (*view_studentid)(StudentsModule *self);
	void (*view_all_classes)(StudentsModule *self);
	void (*view_by_name_all_classes)(StudentsModule *self);
	void (*edit_menu)(StudentsModule *self);
	void (*edit_student_by_class)(StudentsModule *self);
	void (*edit_student_studentid)(StudentsModule *self);
	void (*delete_menu)(StudentsModule *self);
	void (*delete_student_by_class)(StudentsModule *self);
	void (*delete_student_studentid)(StudentsModule *self);

	void (*add_student)(StudentsModule *self);
	void (*edit_student)(StudentsModule *self, const char *table, const char *student_id);
	void (*delete_student)(StudentsModule *self, const char *table, const char *student_id);
	void (*sort_class_by_total)(StudentsModule *self, const char *table);
	void (*sort_all_by_total)(StudentsModule *self);
};

extern StudentsModule Students;

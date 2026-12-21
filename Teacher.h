#pragma once

#include <stdbool.h>

typedef struct TeacherModule TeacherModule;

struct TeacherModule
{
	void (*main)(TeacherModule *self);
	void (*students)(TeacherModule *self);
	void (*edit_account)(TeacherModule *self);
};

extern TeacherModule Teacher;

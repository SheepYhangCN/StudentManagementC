#pragma once

#include <stdbool.h>

typedef struct AdminModule AdminModule;

struct AdminModule
{
	void (*main)(AdminModule *self);
	void (*accounts)(AdminModule *self);
	void (*students)(AdminModule *self);
	void (*add_account)(AdminModule *self);
	void (*edit_account)(AdminModule *self);
	void (*delete_account)(AdminModule *self);
	void (*reset_password)(AdminModule *self);
};

extern AdminModule Admin;

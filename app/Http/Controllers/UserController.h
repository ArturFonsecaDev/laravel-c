#ifndef LARAVEL_C_USER_CONTROLLER_H
#define LARAVEL_C_USER_CONTROLLER_H
#include "route.h"
typedef struct { RouteHandler show; } UserControllerActions;
extern const UserControllerActions UserController;
#endif

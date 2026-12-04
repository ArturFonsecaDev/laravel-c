#ifndef LARAVEL_C_DATABASE_H
#define LARAVEL_C_DATABASE_H
#include "model.h"

typedef struct pg_conn Database;
Database *database_connect(void);
void database_use(Database *connection);
void database_disconnect(Database *connection);
ModelResult database_select(const ModelDefinition *definition, const char *column, int value);
void database_release(ModelResult *result);
#endif

#include "model.h"
#include "database.h"
#include <string.h>

/* One immediate chain per thread; find() does not modify the chain. */
static _Thread_local struct {
    const ModelDefinition *definition;
    const char *column;
    int value;
    int invalid;
} pending;

static ModelQuery where(const char *column, int value);
static ModelResult first(void);
static const ModelQuery fluent = {where, first};

static ModelQuery where(const char *column, int value)
{
    /* This tiny ORM supports a single integer primary-key predicate. */
    if (!pending.definition || pending.column || !column || strcmp(column, "id") != 0 || value < 1) {
        pending.invalid = 1;
    } else {
        pending.column = "id";
        pending.value = value;
    }
    return fluent;
}

static ModelResult first(void)
{
    const ModelDefinition *definition = pending.definition;
    const char *column = pending.column;
    int value = pending.value;
    int invalid = pending.invalid;
    pending.definition = NULL;
    pending.column = NULL;
    pending.invalid = 0;
    if (!definition || invalid) return (ModelResult){MODEL_INVALID_QUERY, NULL};
    return database_select(definition, column, value);
}

ModelQuery model_query(const ModelDefinition *definition)
{
    pending.definition = definition;
    pending.column = NULL;
    pending.value = 0;
    pending.invalid = 0;
    return fluent;
}

ModelResult model_find(const ModelDefinition *definition, int id)
{
    if (!definition || id < 1) return (ModelResult){MODEL_INVALID_QUERY, NULL};
    return database_select(definition, "id", id);
}

void model_release(ModelResult *result)
{
    database_release(result);
}

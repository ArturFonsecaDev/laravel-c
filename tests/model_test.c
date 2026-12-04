#include "model.h"
#include "database.h"
#include "app/Models/User.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int calls, fail;
static const char *last_column;
static int last_value;

/* A recording driver tests real model methods without a PostgreSQL installation. */
ModelResult database_select(const ModelDefinition *definition, const char *column, int value)
{
    assert(strcmp(definition->table, "users") == 0);
    assert(strcmp(definition->columns, "id, name, email") == 0);
    ++calls;
    last_column = column;
    last_value = value;
    if (fail) return (ModelResult){MODEL_DATABASE_ERROR, NULL};
    return (ModelResult){!column || value == 1 ? MODEL_FOUND : MODEL_NOT_FOUND, NULL};
}
void database_release(ModelResult *result) { result->attributes = NULL; }

int main(void)
{
    assert(User.find(1).status == MODEL_FOUND);
    assert(strcmp(last_column, "id") == 0 && last_value == 1);
    assert(User.find(10001).status == MODEL_NOT_FOUND);
    int before = calls;
    assert(User.find(0).status == MODEL_INVALID_QUERY);
    assert(User.find(-1).status == MODEL_INVALID_QUERY);
    assert(calls == before);
    assert(User.query().where("id", 1).first().status == MODEL_FOUND);
    assert(last_value == 1 && strcmp(last_column, "id") == 0);
    assert(User.where("id", 10001).first().status == MODEL_NOT_FOUND);
    assert(User.query().first().status == MODEL_FOUND && last_column == NULL);
    before = calls;
    assert(User.where("name", 1).first().status == MODEL_INVALID_QUERY);
    assert(User.where("id; DROP TABLE users", 1).first().status == MODEL_INVALID_QUERY);
    assert(User.where(NULL, 1).first().status == MODEL_INVALID_QUERY);
    assert(User.where("id", 0).first().status == MODEL_INVALID_QUERY);
    assert(User.query().where("id", 1).where("id", 2).first().status == MODEL_INVALID_QUERY);
    assert(calls == before); /* Invalid predicates never reach the driver. */
    ModelQuery query = User.where("id", 1);
    assert(User.find(2).status == MODEL_NOT_FOUND); /* find does not overwrite a chain. */
    assert(query.first().status == MODEL_FOUND && last_value == 1);
    assert(query.first().status == MODEL_INVALID_QUERY); /* A chain is consumed once. */
    fail = 1;
    assert(User.find(1).status == MODEL_DATABASE_ERROR);
    assert(User.where("id", 1).first().status == MODEL_DATABASE_ERROR);
    fail = 0;
    ModelResult result = User.find(1);
    model_release(&result);
    puts("Minimal model, find, fluent queries and driver failure tests passed");
    return 0;
}

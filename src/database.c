#include "database.h"
#include <libpq-fe.h>
#include <json-c/json.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static _Thread_local Database *active_connection;

Database *database_connect(void)
{
    return PQconnectdb("connect_timeout=2 options='-c statement_timeout=2000'");
}

void database_use(Database *connection) { active_connection = connection; }
void database_disconnect(Database *connection)
{
    if (active_connection == connection) active_connection = NULL;
    PQfinish(connection);
}

ModelResult database_select(const ModelDefinition *definition, const char *column, int value)
{
    if (!definition || (column && strcmp(column, "id") != 0))
        return (ModelResult){MODEL_INVALID_QUERY, NULL};
    Database *connection = active_connection;
    if (!connection) return (ModelResult){MODEL_DATABASE_ERROR, NULL};
    if (PQstatus(connection) != CONNECTION_OK) PQreset(connection);
    if (PQstatus(connection) != CONNECTION_OK) return (ModelResult){MODEL_DATABASE_ERROR, NULL};
    /* Table and projection come exclusively from MODEL declarations, never HTTP input. */
    char sql[512];
    int size = snprintf(sql, sizeof(sql), "SELECT %s FROM %s %s LIMIT 1",
        definition->columns, definition->table, column ? "WHERE id = $1" : "ORDER BY id");
    if (size < 0 || (size_t)size >= sizeof(sql)) return (ModelResult){MODEL_INVALID_QUERY, NULL};
    char identifier[12];
    snprintf(identifier, sizeof(identifier), "%d", value);
    const char *parameters[] = {identifier};
    PGresult *rows = PQexecParams(connection, sql, column ? 1 : 0, NULL,
                                 column ? parameters : NULL, NULL, NULL, 0);
    if (!rows || PQresultStatus(rows) != PGRES_TUPLES_OK) {
        if (rows) PQclear(rows);
        return (ModelResult){MODEL_DATABASE_ERROR, NULL};
    }
    if (PQntuples(rows) == 0) {
        PQclear(rows);
        return (ModelResult){MODEL_NOT_FOUND, NULL};
    }
    struct json_object *attributes = json_object_new_object();
    if (!attributes) {
        PQclear(rows);
        return (ModelResult){MODEL_DATABASE_ERROR, NULL};
    }
    for (int field = 0; field < PQnfields(rows); ++field) {
        struct json_object *attribute = NULL;
        if (!PQgetisnull(rows, 0, field)) {
            const char *text = PQgetvalue(rows, 0, field);
            /* PostgreSQL int2, int4 and int8 are JSON integers; other fields are strings. */
            Oid type = PQftype(rows, field);
            attribute = (type == 20 || type == 21 || type == 23)
                ? json_object_new_int64(strtoll(text, NULL, 10)) : json_object_new_string(text);
        }
        json_object_object_add(attributes, PQfname(rows, field), attribute);
    }
    PQclear(rows);
    return (ModelResult){MODEL_FOUND, attributes};
}

void database_release(ModelResult *result)
{
    if (result && result->attributes) {
        json_object_put(result->attributes);
        result->attributes = NULL;
    }
}

#ifndef LARAVEL_C_MODEL_H
#define LARAVEL_C_MODEL_H

struct json_object;
typedef enum { MODEL_FOUND, MODEL_NOT_FOUND, MODEL_DATABASE_ERROR, MODEL_INVALID_QUERY } ModelStatus;
typedef struct {
    ModelStatus status;
    struct json_object *attributes;
} ModelResult;

typedef struct {
    const char *table;
    const char *columns;
} ModelDefinition;

typedef struct ModelQuery ModelQuery;
struct ModelQuery {
    ModelQuery (*where)(const char *column, int value);
    ModelResult (*first)(void);
};

typedef struct {
    ModelResult (*find)(int id);
    ModelQuery (*query)(void);
    ModelQuery (*where)(const char *column, int value);
} Model;

ModelResult model_find(const ModelDefinition *definition, int id);
ModelQuery model_query(const ModelDefinition *definition);
void model_release(ModelResult *result);

/* The facade binds ordinary C function pointers to immutable model metadata. */
#define MODEL(Name, Table, Columns) \
    static const ModelDefinition Name##_definition = {Table, Columns}; \
    static ModelResult Name##_find(int id) \
    { return model_find(&Name##_definition, id); } \
    static ModelQuery Name##_query(void) \
    { return model_query(&Name##_definition); } \
    static ModelQuery Name##_where(const char *column, int value) \
    { return model_query(&Name##_definition).where(column, value); } \
    const Model Name = {Name##_find, Name##_query, Name##_where}

#endif

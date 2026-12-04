#ifndef LARAVEL_C_ROUTE_H
#define LARAVEL_C_ROUTE_H
#include <stddef.h>

typedef struct Request Request;
typedef void (*RouteHandler)(Request *request);
typedef struct {
    const char *pattern;
    RouteHandler handler;
} RouteDefinition;
typedef struct {
    const RouteDefinition *route;
    const char *parameter;
} RouteMatch;
typedef struct {
    int (*get)(const char *pattern, RouteHandler handler);
} Router;
extern const Router Route;

/* Patterns are static strings with one terminal {id} parameter. */
void route_reset(void);
RouteMatch route_match(const char *path);
int parse_positive_id(const char *value, int *id);
int register_api_routes(void);
#endif

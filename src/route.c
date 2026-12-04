#include "route.h"
#include <string.h>

static RouteDefinition definitions[16];
static size_t count;

static int get(const char *pattern, RouteHandler handler)
{
    if (!pattern || !handler || count == sizeof(definitions) / sizeof(definitions[0])) return 0;
    const char *parameter = strstr(pattern, "{id}");
    if (!parameter || parameter == pattern || parameter[-1] != '/' || parameter[4] != '\0' ||
        strchr(pattern, '{') != parameter) return 0;
    for (size_t i = 0; i < count; ++i)
        if (strcmp(definitions[i].pattern, pattern) == 0) return 0;
    definitions[count++] = (RouteDefinition){pattern, handler};
    return 1;
}

const Router Route = {get};
void route_reset(void) { count = 0; }

RouteMatch route_match(const char *path)
{
    if (!path) return (RouteMatch){NULL, NULL};
    for (size_t i = 0; i < count; ++i) {
        const char *pattern = definitions[i].pattern;
        size_t prefix = strlen(pattern) - 4;
        if (strncmp(path, pattern, prefix) != 0) continue;
        const char *value = path + prefix;
        if (!*value || strchr(value, '/')) continue;
        return (RouteMatch){&definitions[i], value};
    }
    return (RouteMatch){NULL, NULL};
}

int parse_positive_id(const char *value, int *id)
{
    if (!value) return 0;
    size_t length = strlen(value);
    if (!length || length > 10) return 0;
    unsigned long long number = 0;
    for (size_t i = 0; i < length; ++i) {
        if (value[i] < '0' || value[i] > '9') return 0;
        number = number * 10 + (unsigned)(value[i] - '0');
    }
    if (number == 0 || number > 2147483647ULL) return 0;
    *id = (int)number;
    return 1;
}

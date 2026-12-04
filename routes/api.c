#include "route.h"
#include "app/Http/Controllers/UserController.h"

int register_api_routes(void)
{
    return Route.get("/api/users/{id}", UserController.show);
}

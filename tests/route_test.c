#include "route.h"
#include "app/Http/Controllers/UserController.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void show(Request *request) { (void)request; }
const UserControllerActions UserController = {.show = show};

int main(void)
{
    route_reset();
    assert(register_api_routes());
    assert(!Route.get("/api/users/{id}", show));
    assert(!Route.get("/api/users/{name}", show));
    assert(!Route.get("/api/users/{id}/extra", show));
    assert(!Route.get(NULL, show));
    assert(!Route.get("/api/users/{id}", NULL));
    RouteMatch match = route_match("/api/users/1");
    assert(match.route && match.route->handler == UserController.show);
    assert(strcmp(match.parameter, "1") == 0);
    int id = 0;
    assert(parse_positive_id(match.parameter, &id) && id == 1);
    assert(parse_positive_id("0001", &id) && id == 1);
    assert(parse_positive_id("2147483647", &id) && id == 2147483647);
    const char *invalid[] = {"", "0", "-1", "+1", "1x", "2147483648",
        "99999999999999999999999999999999", " 1"};
    for (unsigned i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
        assert(!parse_positive_id(invalid[i], &id));
    assert(!parse_positive_id(NULL, &id));
    assert(route_match("/api/users/abc").route); /* Validation belongs to the controller. */
    const char *missing[] = {"/", "/api/users", "/api/users/", "/api/users/1/extra", "/api/users/1/", "/other"};
    for (unsigned i = 0; i < sizeof(missing) / sizeof(missing[0]); ++i)
        assert(!route_match(missing[i]).route);
    assert(!route_match(NULL).route);
    assert(Route.get("/people/{id}", show));
    assert(route_match("/people/42").route);
    assert(strcmp(route_match("/people/42").parameter, "42") == 0);
    route_reset();
    assert(!route_match("/api/users/1").route);
    char patterns[17][32];
    for (int i = 0; i < 17; ++i) {
        snprintf(patterns[i], sizeof(patterns[i]), "/resource%d/{id}", i);
        assert(Route.get(patterns[i], show) == (i < 16));
    }
    route_reset();
    puts("Expressive route registration, dispatch and ID boundary tests passed");
    return 0;
}

#include "UserController.h"
#include "app/Models/User.h"
#include "http.h"

static void show(Request *request)
{
    int id;
    if (!parse_positive_id(request->id, &id)) {
        respond_error(request, 400, "Invalid user ID");
        return;
    }
    respond_model(request, User.find(id));
}

const UserControllerActions UserController = {.show = show};

#ifndef LARAVEL_C_HTTP_H
#define LARAVEL_C_HTTP_H
#include "model.h"
#include "route.h"
#include <event2/http.h>
#include <json-c/json.h>

struct Request {
    struct evhttp_request *http;
    const char *id;
};
void respond_json(Request *request, int status, struct json_object *body);
void respond_error(Request *request, int status, const char *message);
/* Consumes the model result, including its attributes. */
void respond_model(Request *request, ModelResult result);
void dispatch_request(struct evhttp_request *request, void *context);
#endif

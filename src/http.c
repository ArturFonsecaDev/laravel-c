#include "http.h"
#include <event2/buffer.h>
#include <stdlib.h>
#include <string.h>

void respond_json(Request *request, int status, struct json_object *body)
{
    struct evbuffer *buffer = evbuffer_new();
    if (!buffer) {
        json_object_put(body);
        evhttp_send_error(request->http, 500, "Allocation failed");
        return;
    }
    evhttp_add_header(evhttp_request_get_output_headers(request->http), "Content-Type", "application/json");
    evhttp_add_header(evhttp_request_get_output_headers(request->http), "Cache-Control", "no-store");
    evbuffer_add_printf(buffer, "%s", json_object_to_json_string_ext(body, JSON_C_TO_STRING_PLAIN));
    evhttp_send_reply(request->http, status, NULL, buffer);
    evbuffer_free(buffer);
    json_object_put(body);
}

void respond_error(Request *request, int status, const char *message)
{
    struct json_object *body = json_object_new_object();
    json_object_object_add(body, "error", json_object_new_string(message));
    respond_json(request, status, body);
}

void respond_model(Request *request, ModelResult result)
{
    if (result.status == MODEL_FOUND) {
        respond_json(request, 200, result.attributes);
        return;
    }
    model_release(&result);
    if (result.status == MODEL_NOT_FOUND) respond_error(request, 404, "Not found");
    else if (result.status == MODEL_INVALID_QUERY) respond_error(request, 400, "Invalid query");
    else respond_error(request, 503, "Database unavailable");
}

void dispatch_request(struct evhttp_request *raw_request, void *context)
{
    (void)context;
    Request request = {raw_request, NULL};
    struct evhttp_uri *uri = evhttp_uri_parse(evhttp_request_get_uri(raw_request));
    if (!uri) { respond_error(&request, 400, "Invalid request"); return; }
    const char *raw_path = evhttp_uri_get_path(uri);
    size_t length = 0;
    char *path = raw_path ? evhttp_uridecode(raw_path, 0, &length) : NULL;
    if (path && strlen(path) != length) {
        free(path);
        evhttp_uri_free(uri);
        respond_error(&request, 400, "Invalid request");
        return;
    }
    RouteMatch match = route_match(path);
    if (!match.route) respond_error(&request, 404, "Not found");
    else if (evhttp_request_get_command(raw_request) != EVHTTP_REQ_GET) {
        evhttp_add_header(evhttp_request_get_output_headers(raw_request), "Allow", "GET");
        respond_error(&request, 405, "Method not allowed");
    } else {
        request.id = match.parameter;
        match.route->handler(&request);
    }
    free(path);
    evhttp_uri_free(uri);
}

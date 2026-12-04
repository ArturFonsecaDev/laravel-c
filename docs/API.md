# The API, for people who read past the announcement

## Expressive routes. Familiar models.

C has no `::` operator. Namespaced function-pointer facades provide the closest ordinary C syntax:

```c
// routes/api.c
return Route.get("/api/users/{id}", UserController.show);

// app/Models/User.c — the entire model definition
MODEL(User, "users", "id, name, email");

// app/Http/Controllers/UserController.c
respond_model(request, User.find(id));
```

The minimal fluent query API is real, too:

```c
ModelResult user = User.find(1);
model_release(&user);

ModelResult same_user = User.query().where("id", 1).first();
model_release(&same_user);

// A short form, and the first user ordered by primary key:
respond_model(request, User.where("id", 1).first());
respond_model(request, User.query().first());
```

Each `ModelResult` distinguishes a found model, a missing model, a database error, and an invalid query. Found attributes are an owned JSON object, hydrated from PostgreSQL column names/types. `respond_model` consumes the result and handles JSON/status codes; otherwise call `model_release` once. Models do not own the worker's database connection.

The query builder supports **one integer `id` predicate**, `first()`, and `find()`. Unsupported columns, repeated predicates and nonpositive IDs are rejected before SQL execution. No writes, relationships, migrations, arbitrary filters or general SQL builder are implemented. Each thread has one immediate fluent chain; complete it before starting another. `first()` consumes it. Do not retain multiple builders. `find()` is independent of that chain. The server runs synchronous requests in separate worker processes.

Routes use immutable string patterns with one final `{id}` parameter; registration rejects duplicate or unsupported patterns. The router extracts the parameter and the controller validates the positive 32-bit ID. There is no per-request route registration or model connection setup.

The PHP control group uses the corresponding Laravel syntax:

```php
Route::get('/users/{id}', UserController::class); // The API group adds /api.

final class User extends Model
{
    public $timestamps = false;
}

$user = User::find((int) $id);
```


[Back to the questionable business decision](../README.md).

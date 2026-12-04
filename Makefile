CC ?= cc
CPPFLAGS += -I. -Isrc $(shell pkg-config --cflags libevent libpq json-c 2>/dev/null)
CFLAGS ?= -O3 -DNDEBUG
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic
LDLIBS += $(shell pkg-config --libs libevent libpq json-c 2>/dev/null)
SOURCES = src/main.c src/database.c src/model.c src/route.c src/http.c routes/api.c app/Models/User.c app/Http/Controllers/UserController.c
HEADERS = $(wildcard src/*.h app/Models/*.h app/Http/Controllers/*.h)
ROUTE_TEST_SOURCES = src/route.c routes/api.c tests/route_test.c
MODEL_TEST_SOURCES = src/model.c app/Models/User.c tests/model_test.c

.PHONY: all clean test test-sanitize up down smoke bench lock versions memory
all: artisan
artisan: $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@ $(LDFLAGS) $(LDLIBS)
build/route-test: $(ROUTE_TEST_SOURCES) src/route.h app/Http/Controllers/UserController.h
	mkdir -p build
	$(CC) -I. -Isrc -std=c11 -Wall -Wextra -Wpedantic -Werror $(ROUTE_TEST_SOURCES) -o $@
build/model-test: $(MODEL_TEST_SOURCES) src/model.h src/database.h app/Models/User.h
	mkdir -p build
	$(CC) -I. -Isrc -std=c11 -Wall -Wextra -Wpedantic -Werror $(MODEL_TEST_SOURCES) -o $@
test: build/route-test build/model-test
	./build/route-test
	./build/model-test
test-sanitize:
	mkdir -p build
	$(CC) -I. -Isrc -std=c11 -g -Wall -Wextra -Wpedantic -fsanitize=address,undefined $(ROUTE_TEST_SOURCES) -o build/route-sanitize
	./build/route-sanitize
	$(CC) -I. -Isrc -std=c11 -g -Wall -Wextra -Wpedantic -fsanitize=address,undefined $(MODEL_TEST_SOURCES) -o build/model-sanitize
	./build/model-sanitize
up:
	docker compose up --build -d --wait
	$(MAKE) lock
smoke:
	sh scripts/smoke.sh
memory:
	sh scripts/memory.sh
bench:
	sh scripts/bench.sh
lock:
	docker compose cp laravel:/app/composer.lock baseline/laravel/composer.lock
versions:
	docker compose exec -T c cat /usr/local/share/laravel-c-build.txt
	docker compose exec -T laravel php --version
	docker compose exec -T laravel php artisan --version
down:
	docker compose down
clean:
	rm -f artisan build/route-test build/route-sanitize build/model-test build/model-sanitize

"""HTTP/PostgreSQL integration checks. Run inside the tools container."""
import argparse
import http.client
import json
import os
import time
from urllib.parse import urlsplit

URLS = [os.environ.get("C_URL", "http://gateway:8080"),
        os.environ.get("PHP_URL", "http://gateway:8081")]
EXPECTED = {"id": 1, "name": "Taylor", "email": "taylor@example.com"}


def fetch(base, path="/api/users/1", method="GET"):
    url = urlsplit(base)
    connection = http.client.HTTPConnection(url.hostname, url.port, timeout=12)
    try:
        connection.request(method, path)
        response = connection.getresponse()
        data = response.read()
        assert response.getheader("Content-Type", "").startswith("application/json"), (base, data)
        return response.status, json.loads(data) if data else None, dict(response.getheaders())
    finally:
        connection.close()


def expect_all(path, status, body, method="GET"):
    for base in URLS:
        actual_status, actual_body, headers = fetch(base, path, method)
        assert (actual_status, actual_body) == (status, body), (base, path, actual_status, actual_body)
        if status == 405:
            assert headers.get("Allow") == "GET", headers


def ready():
    deadline = time.monotonic() + 40
    last_error = None
    while time.monotonic() < deadline:
        try:
            expect_all("/api/users/1", 200, EXPECTED)
            return
        except (AssertionError, OSError, ValueError, http.client.HTTPException) as error:
            last_error = error
            time.sleep(1)
    raise AssertionError(f"Applications did not recover: {last_error}")


def run():
    ready()
    for path in ["/api/users/1", "/api/users/0001", "/api/users/1?source=smoke"]:
        expect_all(path, 200, EXPECTED)
    for value in ["0", "-1", "+1", "abc", "1x", "2147483648", "999999999999999999999999"]:
        expect_all("/api/users/" + value, 400, {"error": "Invalid user ID"})
    for path in ["/missing", "/api/users", "/api/users/", "/api/users/1/extra", "/api/users/1/"]:
        expect_all(path, 404, {"error": "Not found"})
    for value in ["10001", "2147483647"]:
        expect_all("/api/users/" + value, 404, {"error": "Not found"})
    for method in ["POST", "PUT", "PATCH", "DELETE", "OPTIONS"]:
        expect_all("/api/users/1", 405, {"error": "Method not allowed"}, method)
    for base in URLS:
        status, body, headers = fetch(base, method="HEAD")
        assert status == 405 and body is None and headers.get("Allow") == "GET"
        url = urlsplit(base)
        connection = http.client.HTTPConnection(url.hostname, url.port, timeout=12)
        try:
            for _ in range(25):
                connection.request("GET", "/api/users/1")
                response = connection.getresponse()
                assert response.status == 200 and json.loads(response.read()) == EXPECTED
                assert not response.will_close, "HTTP keep-alive unexpectedly disabled"
        finally:
            connection.close()

    import psycopg2
    database = psycopg2.connect(connect_timeout=3)
    database.autocommit = True
    with database.cursor() as cursor:
        cursor.execute("SELECT name, email FROM users WHERE id = 1")
        original = cursor.fetchone()
        name = 'Taylor "Pointers" \u2014 a\\b\nline'
        email = "updated@example.com"
        try:
            cursor.execute("UPDATE users SET name = %s, email = %s WHERE id = 1", (name, email))
            expect_all("/api/users/1", 200, {"id": 1, "name": name, "email": email})
        finally:
            cursor.execute("UPDATE users SET name = %s, email = %s WHERE id = 1", original)
            database.close()
    expect_all("/api/users/1", 200, EXPECTED)
    print("PASS: JSON, ID boundaries, methods, 404s, keep-alive, live DB reads and JSON escaping")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--database-down", action="store_true")
    parser.add_argument("--recovery", action="store_true")
    args = parser.parse_args()
    if args.database_down:
        expect_all("/api/users/1", 503, {"error": "Database unavailable"})
        print("PASS: both APIs return 503 with PostgreSQL stopped")
    elif args.recovery:
        ready()
        print("PASS: both APIs recover after PostgreSQL restarts")
    else:
        run()

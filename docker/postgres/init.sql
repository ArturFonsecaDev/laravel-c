CREATE TABLE users (
    id INTEGER PRIMARY KEY,
    name TEXT NOT NULL,
    email TEXT NOT NULL
);
INSERT INTO users (id, name, email)
SELECT n, 'User ' || n, 'user' || n || '@example.com'
FROM generate_series(1, 10000) AS n;
UPDATE users SET name = 'Taylor', email = 'taylor@example.com' WHERE id = 1;
ALTER ROLE benchmark SET statement_timeout = '2s';
ANALYZE users;

CREATE TABLE users (id INT, name TEXT, age INT);
INSERT INTO users VALUES (1, 'Alice', 21);
INSERT INTO users VALUES (2, 'Bob', 24);
SELECT * FROM users;
SELECT name, age FROM users WHERE age > 21;
UPDATE users SET age = 25 WHERE id = 2;
DELETE FROM users WHERE id = 1;
SELECT * FROM users;

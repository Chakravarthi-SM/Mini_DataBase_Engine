
-- ============================================================
-- MiniDB Sample SQL Script
-- Demonstrates the supported SQL operations
-- ============================================================


-- 1. CREATE TABLE
-- Create a students table with different data types.

CREATE TABLE students (
    id INT,
    name TEXT,
    age INT,
    cgpa DOUBLE,
    active BOOL
);


-- 2. INSERT RECORDS
-- Insert sample student records.

INSERT INTO students VALUES (101, 'Rahul', 21, 8.5, TRUE);

INSERT INTO students VALUES (102, 'Priya', 22, 9.1, TRUE);

INSERT INTO students VALUES (103, 'Arjun', 20, 7.8, FALSE);

INSERT INTO students VALUES (104, 'Sneha', 21, 8.9, TRUE);


-- 3. SELECT ALL RECORDS
-- Retrieve every column and record.

SELECT * FROM students;


-- 4. SELECT SPECIFIC COLUMNS
-- Retrieve only the name and age columns.

SELECT name, age FROM students;


-- 5. WHERE WITH EQUALITY
-- Find students whose age is exactly 21.

SELECT * FROM students WHERE age = 21;


-- 6. WHERE WITH GREATER THAN
-- Find students with CGPA greater than 8.5.

SELECT * FROM students WHERE cgpa > 8.5;


-- 7. WHERE WITH LESS THAN
-- Find students with CGPA below 9.0.

SELECT * FROM students WHERE cgpa < 9.0;


-- 8. WHERE WITH GREATER THAN OR EQUAL TO
-- Find students aged 21 or older.

SELECT * FROM students WHERE age >= 21;


-- 9. WHERE WITH LESS THAN OR EQUAL TO
-- Find students aged 21 or younger.

SELECT * FROM students WHERE age <= 21;


-- 10. WHERE WITH NOT EQUAL TO
-- Find students who are not 21 years old.

SELECT * FROM students WHERE age != 21;


-- 11. BOOLEAN CONDITION
-- Retrieve only active students.

SELECT * FROM students WHERE active = TRUE;


-- 12. UPDATE
-- Update Rahul's age.

UPDATE students SET age = 23 WHERE id = 101;


-- 13. VERIFY UPDATE
-- Retrieve Rahul's updated record.

SELECT * FROM students WHERE id = 101;


-- 14. DELETE
-- Delete Arjun's record.

DELETE FROM students WHERE id = 103;


-- 15. VERIFY DELETE
-- Retrieve all remaining records.

SELECT * FROM students;


-- 16. VERIFY REMAINING RECORD COUNT
-- Check the remaining student records.

SELECT id, name FROM students;

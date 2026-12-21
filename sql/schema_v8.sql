CREATE DATABASE IF NOT EXISTS biblio_service_v8 CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
USE biblio_service_v8;

CREATE TABLE IF NOT EXISTS readers (
    id INT AUTO_INCREMENT PRIMARY KEY,
    full_name VARCHAR(200) NOT NULL UNIQUE,
    ticket_no VARCHAR(40) NOT NULL DEFAULT '',
    reader_category VARCHAR(80) NOT NULL DEFAULT 'Читач',
    active_loans INT NOT NULL DEFAULT 0,
    debt_uah DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    password_salt VARCHAR(32) NOT NULL DEFAULT '',   -- сіль пароля читача
    password_hash VARCHAR(64) NOT NULL DEFAULT ''    -- SHA-256(сіль + ':' + пароль); порожньо = ще не задано (початковий пароль 1234 встановить програма або upgrade_passwords.sql)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT IGNORE INTO readers (id, full_name, ticket_no, reader_category, active_loans, debt_uah) VALUES
  (1, 'Коваленко Олена Сергіївна', '№1042', 'Студент', 2, 0.00),
  (2, 'Мельник Ігор Володимирович', '№1089', 'Викладач', 3, 0.00),
  (3, 'Ткаченко Марія Петрівна', '№1115', 'Читач', 1, 15.00);

CREATE TABLE IF NOT EXISTS section_records (
    id INT AUTO_INCREMENT PRIMARY KEY,
    section_name VARCHAR(64) NOT NULL,
    field1 VARCHAR(255) NOT NULL,
    field2 VARCHAR(255) NOT NULL DEFAULT '',
    field3 VARCHAR(255) NOT NULL DEFAULT '',
    field4 VARCHAR(255) NOT NULL DEFAULT '',
    field5 VARCHAR(255) NOT NULL DEFAULT '',
    updated_by VARCHAR(200) NOT NULL DEFAULT 'адмін',
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    INDEX idx_section_name (section_name)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

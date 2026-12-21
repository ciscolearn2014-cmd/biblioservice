-- Паролі читачів для вже створеної бази (запускає адміністратор БД, якщо в облікового запису програми
-- немає права ALTER). Програма виконує те саме автоматично. Ідемпотентний: можна запускати повторно.
USE biblio_service_v8;

SET @has_salt = (SELECT COUNT(*) FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'readers' AND COLUMN_NAME = 'password_salt');
SET @ddl = IF(@has_salt = 0,
  'ALTER TABLE readers ADD COLUMN password_salt VARCHAR(32) NOT NULL DEFAULT ''''', 'SELECT 1');
PREPARE st FROM @ddl; EXECUTE st; DEALLOCATE PREPARE st;

SET @has_hash = (SELECT COUNT(*) FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'readers' AND COLUMN_NAME = 'password_hash');
SET @ddl = IF(@has_hash = 0,
  'ALTER TABLE readers ADD COLUMN password_hash VARCHAR(64) NOT NULL DEFAULT ''''', 'SELECT 1');
PREPARE st FROM @ddl; EXECUTE st; DEALLOCATE PREPARE st;

-- Початковий пароль 1234 для читачів, у яких пароля ще немає.
-- Хеш = SHA-256(сіль + ':' + пароль), як у програмі.
UPDATE readers SET password_salt = SUBSTRING(MD5(CONCAT(RAND(), id, full_name)), 1, 16) WHERE password_salt = '';
UPDATE readers SET password_hash = SHA2(CONCAT(password_salt, ':', '1234'), 256) WHERE password_hash = '';

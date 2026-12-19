-- Додаткові об'єкти на стороні сервера (необов'язково): захист цілісності.
USE biblio_service_v8;
DELIMITER //

-- Кількість активних видач читача не може бути від'ємною
CREATE TRIGGER trg_readers_bu BEFORE UPDATE ON readers
FOR EACH ROW
BEGIN
    IF NEW.active_loans < 0 THEN
        SET NEW.active_loans = 0;
    END IF;
END//

-- Вартість платної послуги: 0 — копіювання, 1 — ламінування, 2 — Інтернет
CREATE FUNCTION fn_service_fee(kind_index INT, quantity INT)
RETURNS DECIMAL(10,2) DETERMINISTIC
BEGIN
    IF quantity <= 0 THEN RETURN 0.00; END IF;
    RETURN quantity * CASE kind_index
        WHEN 1 THEN 15.00
        WHEN 2 THEN 0.50
        ELSE 2.50 END;
END//

DELIMITER ;

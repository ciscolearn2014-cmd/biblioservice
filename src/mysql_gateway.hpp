#pragma once
#include <windows.h>
#include <wincrypt.h>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <string>
#include <vector>

#pragma comment(lib, "crypt32.lib")

namespace biblioservice::db {

struct MySqlConfig {
    std::wstring host{L"127.0.0.1"};
    std::wstring port{L"3306"};
    std::wstring database{L"biblio_service_v8"};
    std::wstring db_user{L"root"};
    std::wstring db_password{L""};
    std::wstring mysql_exe{L"mysql"};
    int sync_interval_sec{5};
};

// ---- Збереження налаштувань підключення між запусками ----
// Файл %APPDATA%\BiblioService\settings.ini; пароль БД зберігається зашифрованим (Windows DPAPI,
// доступний лише поточному користувачу Windows).
inline std::wstring settingsFilePath() {
    wchar_t base[MAX_PATH]{};
    const DWORD n = GetEnvironmentVariableW(L"APPDATA", base, MAX_PATH);
    std::wstring dir = (n > 0 && n < MAX_PATH) ? std::wstring(base) + L"\\BiblioService" : std::wstring(L".");
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir + L"\\settings.ini";
}

inline std::wstring protectToHex(const std::wstring& plain) {
    if (plain.empty()) {
        return L"";
    }
    DATA_BLOB in{ static_cast<DWORD>(plain.size() * sizeof(wchar_t)),
                  reinterpret_cast<BYTE*>(const_cast<wchar_t*>(plain.data())) };
    DATA_BLOB out{};
    if (!CryptProtectData(&in, L"BiblioService", nullptr, nullptr, nullptr, 0, &out)) {
        return L"";
    }
    static const wchar_t* digits = L"0123456789abcdef";
    std::wstring hex;
    for (DWORD i = 0; i < out.cbData; ++i) {
        hex.push_back(digits[out.pbData[i] >> 4]);
        hex.push_back(digits[out.pbData[i] & 0x0f]);
    }
    LocalFree(out.pbData);
    return hex;
}

inline std::wstring unprotectFromHex(const std::wstring& hex) {
    if (hex.empty() || hex.size() % 2 != 0) {
        return L"";
    }
    std::vector<BYTE> bytes(hex.size() / 2);
    for (size_t i = 0; i < bytes.size(); ++i) {
        wchar_t pair[3] = { hex[i * 2], hex[i * 2 + 1], 0 };
        wchar_t* end = nullptr;
        const long v = wcstol(pair, &end, 16);
        if (end == pair || *end != 0) {
            return L"";
        }
        bytes[i] = static_cast<BYTE>(v);
    }
    DATA_BLOB in{ static_cast<DWORD>(bytes.size()), bytes.data() };
    DATA_BLOB out{};
    if (!CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, 0, &out)) {
        return L"";
    }
    std::wstring plain(reinterpret_cast<wchar_t*>(out.pbData), out.cbData / sizeof(wchar_t));
    LocalFree(out.pbData);
    return plain;
}

inline MySqlConfig loadMySqlConfig() {
    MySqlConfig cfg;
    const std::wstring path = settingsFilePath();
    auto get = [&](const wchar_t* key, const std::wstring& def) {
        wchar_t buf[1024]{};
        GetPrivateProfileStringW(L"mysql", key, def.c_str(), buf, 1024, path.c_str());
        return std::wstring(buf);
    };
    cfg.host = get(L"host", cfg.host);
    cfg.port = get(L"port", cfg.port);
    cfg.database = get(L"database", cfg.database);
    cfg.db_user = get(L"user", cfg.db_user);
    cfg.mysql_exe = get(L"mysql_exe", cfg.mysql_exe);
    cfg.db_password = unprotectFromHex(get(L"password_dpapi", L""));
    const int interval = static_cast<int>(GetPrivateProfileIntW(L"mysql", L"sync_interval_sec", cfg.sync_interval_sec, path.c_str()));
    cfg.sync_interval_sec = (interval >= 1 && interval <= 3600) ? interval : 5;
    return cfg;
}

inline bool saveMySqlConfig(const MySqlConfig& cfg) {
    const std::wstring path = settingsFilePath();
    bool ok = true;
    auto put = [&](const wchar_t* key, const std::wstring& value) {
        ok = (WritePrivateProfileStringW(L"mysql", key, value.c_str(), path.c_str()) != FALSE) && ok;
    };
    put(L"host", cfg.host);
    put(L"port", cfg.port);
    put(L"database", cfg.database);
    put(L"user", cfg.db_user);
    put(L"mysql_exe", cfg.mysql_exe);
    put(L"password_dpapi", protectToHex(cfg.db_password));
    put(L"sync_interval_sec", std::to_wstring(cfg.sync_interval_sec));
    return ok;
}

struct RemoteRowRecord {
    int id{};
    std::wstring section_name;
    std::wstring field1;
    std::wstring field2;
    std::wstring field3;
    std::wstring field4;
    std::wstring field5;
    std::wstring updated_by;
    std::wstring updated_at;
};

struct RemoteReaderEntry {
    int id{};
    std::wstring full_name;
    std::wstring ticket_no;
    std::wstring reader_category;
    int active_loans{};
    std::wstring debt_uah;
};

// Активна видача (позиція «на руках») з таблиці item_loans
struct RemoteLoan {
    int id{};
    std::wstring reader_name;
    std::wstring item_type;     // назва розділу: «Книги» / «CD/Відео/Аудіо»
    std::wstring item_title;
    std::wstring due_date;      // дд.мм.рррр
    std::wstring issued_by;
    int days_overdue{};         // > 0 — прострочено, 0 — строк спливає сьогодні, < 0 — днів до строку
};

// Заявка читача на видачу (reader_reservations, статус «Зарезервовано»)
struct RemoteReservation {
    int id{};
    std::wstring reader_name;
    std::wstring item_type;
    std::wstring item_title;
    std::wstring created_at;
};

enum class LoanOpResult {
    Ok,
    NoReservation,   // бронь не знайдена або вже оброблена іншим екземпляром програми
    NoStock,         // немає вільних примірників
    NoLoan,          // активної видачі не знайдено
    Duplicate,       // читач уже зарезервував цю позицію
    Error            // помилка виконання скрипта (текст — lastError())
};

struct LoanOpOutcome {
    LoanOpResult result{LoanOpResult::Error};
    std::wstring due_date;
    std::wstring reader_name;
    bool stock_updated{true};
};

enum class CredResult {
    Ok,
    NoReader,   // читача з таким ім'ям немає в таблиці readers
    Error       // помилка виконання (текст — lastError())
};

class MySqlSyncGateway {
public:
    explicit MySqlSyncGateway(const MySqlConfig& cfg = MySqlConfig{})
        : cfg_(cfg) {}

    void setConfig(const MySqlConfig& cfg) { cfg_ = cfg; credentials_ready_ = false; }
    const MySqlConfig& config() const noexcept { return cfg_; }
    bool isAvailable() const noexcept { return connected_; }
    const std::wstring& lastError() const noexcept { return last_error_; }

    bool testConnection() {
        const std::wstring out_file = makeTempPath(L"bs_ping.txt");
        std::wstring cmd = buildBaseMySqlPrefix() + L" -e \"SELECT 1;\" > \"" + out_file + L"\" 2>&1";
        const int rc = runHiddenCommand(cmd);
        const std::wstring out_txt = readUtf8File(out_file);
        DeleteFileW(out_file.c_str());

        if (rc == 0 && out_txt.find(L"1") != std::wstring::npos) {
            connected_ = true;
            last_error_.clear();
            return true;
        }
        connected_ = false;
        last_error_ = out_txt.empty() ? L"Не вдалося виконати запит до MySQL." : out_txt;
        return false;
    }

    bool ensureSchema() {
        const std::wstring sql_file = makeTempPath(L"bs_schema.sql");
        const std::string sql_utf8 = buildSchemaSqlUtf8();
        if (!writeUtf8File(sql_file, sql_utf8)) {
            last_error_ = L"Не вдалося записати тимчасовий SQL-скрипт.";
            return false;
        }

        const std::wstring err_file = makeTempPath(L"bs_schema_err.txt");
        std::wstring cmd = buildBaseMySqlPrefix() + L" < \"" + sql_file + L"\" > \"" + err_file + L"\" 2>&1";
        const int rc = runHiddenCommand(cmd);
        const std::wstring err_txt = readUtf8File(err_file);
        DeleteFileW(sql_file.c_str());
        DeleteFileW(err_file.c_str());

        if (rc == 0) {
            connected_ = true;
            last_error_.clear();
            return true;
        }
        connected_ = false;
        if (!err_txt.empty()) {
            last_error_ = err_txt;
        } else {
            wchar_t diag[1024]{};
            swprintf_s(diag, L"Помилка ініціалізації схеми MySQL (код виходу: %d). Команда: %s", rc, cmd.c_str());
            last_error_ = diag;
        }
        return false;
    }

    bool fetchReaders(std::vector<RemoteReaderEntry>& out_readers) {
        out_readers.clear();
        const std::wstring out_file = makeTempPath(L"bs_readers.tsv");
        const std::wstring sql =
            L"USE " + escapeSqlIdent(cfg_.database) +
            L"; SELECT id, full_name, ticket_no, reader_category, active_loans, debt_uah FROM readers ORDER BY id ASC;";
        std::wstring cmd = buildBaseMySqlPrefix() + L" -N -B -e \"" + escapeDoubleQuotes(sql) + L"\" > \"" + out_file + L"\" 2>&1";
        const int rc = runHiddenCommand(cmd);
        const std::wstring raw = readUtf8File(out_file);
        DeleteFileW(out_file.c_str());

        if (rc != 0) {
            last_error_ = raw.empty() ? L"Помилка читання списку читачів з MySQL." : raw;
            return false;
        }

        parseReaderLines(raw, out_readers);
        connected_ = true;
        last_error_.clear();
        return true;
    }

    bool fetchAllRecords(std::vector<RemoteRowRecord>& out_records) {
        out_records.clear();
        const std::wstring out_file = makeTempPath(L"bs_records.tsv");
        const std::wstring sql =
            L"USE " + escapeSqlIdent(cfg_.database) +
            L"; SELECT id, section_name, field1, field2, field3, field4, field5, updated_by, DATE_FORMAT(updated_at, '%H:%i:%s') "
            L"FROM section_records ORDER BY id ASC;";
        std::wstring cmd = buildBaseMySqlPrefix() + L" -N -B -e \"" + escapeDoubleQuotes(sql) + L"\" > \"" + out_file + L"\" 2>&1";
        const int rc = runHiddenCommand(cmd);
        const std::wstring raw = readUtf8File(out_file);
        DeleteFileW(out_file.c_str());

        if (rc != 0) {
            last_error_ = raw.empty() ? L"Помилка завантаження записів із MySQL." : raw;
            return false;
        }

        parseRecordLines(raw, out_records);
        connected_ = true;
        last_error_.clear();
        return true;
    }

    bool upsertRecord(const RemoteRowRecord& rec, int* out_assigned_id = nullptr) {
        const std::wstring sql_file = makeTempPath(L"bs_upsert.sql");
        std::wstring wsql;
        if (rec.id > 0) {
            wsql =
                L"USE " + escapeSqlIdent(cfg_.database) + L";\n"
                L"INSERT INTO section_records (id, section_name, field1, field2, field3, field4, field5, updated_by, updated_at)\n"
                L"VALUES (" + std::to_wstring(rec.id) + L", '" + escapeSqlLiteral(rec.section_name) + L"', '" +
                escapeSqlLiteral(rec.field1) + L"', '" + escapeSqlLiteral(rec.field2) + L"', '" +
                escapeSqlLiteral(rec.field3) + L"', '" + escapeSqlLiteral(rec.field4) + L"', '" +
                escapeSqlLiteral(rec.field5) + L"', '" + escapeSqlLiteral(rec.updated_by) + L"', NOW())\n"
                L"ON DUPLICATE KEY UPDATE\n"
                L"  field1 = VALUES(field1),\n"
                L"  field2 = VALUES(field2),\n"
                L"  field3 = VALUES(field3),\n"
                L"  field4 = VALUES(field4),\n"
                L"  field5 = VALUES(field5),\n"
                L"  updated_by = VALUES(updated_by),\n"
                L"  updated_at = NOW();\n";
        } else {
            wsql =
                L"USE " + escapeSqlIdent(cfg_.database) + L";\n"
                L"INSERT INTO section_records (section_name, field1, field2, field3, field4, field5, updated_by, updated_at)\n"
                L"VALUES ('" + escapeSqlLiteral(rec.section_name) + L"', '" +
                escapeSqlLiteral(rec.field1) + L"', '" + escapeSqlLiteral(rec.field2) + L"', '" +
                escapeSqlLiteral(rec.field3) + L"', '" + escapeSqlLiteral(rec.field4) + L"', '" +
                escapeSqlLiteral(rec.field5) + L"', '" + escapeSqlLiteral(rec.updated_by) + L"', NOW());\n"
                L"SELECT LAST_INSERT_ID();\n";
        }

        if (!writeUtf8File(sql_file, wideToUtf8(wsql))) {
            last_error_ = L"Не вдалося сформувати SQL для збереження запису.";
            return false;
        }

        const std::wstring out_file = makeTempPath(L"bs_upsert_out.txt");
        std::wstring cmd = buildBaseMySqlPrefix() + L" -N -B < \"" + sql_file + L"\" > \"" + out_file + L"\" 2>&1";
        const int rc = runHiddenCommand(cmd);
        const std::wstring out_txt = readUtf8File(out_file);
        DeleteFileW(sql_file.c_str());
        DeleteFileW(out_file.c_str());

        if (rc != 0) {
            last_error_ = out_txt.empty() ? L"Помилка запису в MySQL." : out_txt;
            return false;
        }

        if (out_assigned_id) {
            if (rec.id > 0) {
                *out_assigned_id = rec.id;
            } else {
                const int parsed_id = _wtoi(out_txt.c_str());
                if (parsed_id > 0) {
                    *out_assigned_id = parsed_id;
                }
            }
        }
        connected_ = true;
        last_error_.clear();
        return true;
    }

    bool deleteRecord(int id, const std::wstring& section_name = L"") {
        if (id <= 0) {
            return false;
        }
        std::wstring wsql = L"USE " + escapeSqlIdent(cfg_.database) +
            L"; DELETE FROM section_records WHERE id = " + std::to_wstring(id);
        if (!section_name.empty()) {
            wsql += L" AND section_name = '" + escapeSqlLiteral(section_name) + L"'";
        }
        wsql += L";";

        const std::wstring err_file = makeTempPath(L"bs_del_err.txt");
        std::wstring cmd = buildBaseMySqlPrefix() + L" -e \"" + escapeDoubleQuotes(wsql) + L"\" > \"" + err_file + L"\" 2>&1";
        const int rc = runHiddenCommand(cmd);
        const std::wstring err_txt = readUtf8File(err_file);
        DeleteFileW(err_file.c_str());

        if (rc != 0) {
            last_error_ = err_txt.empty() ? L"Помилка видалення запису в MySQL." : err_txt;
            return false;
        }
        connected_ = true;
        last_error_.clear();
        return true;
    }

    bool upsertReader(const std::wstring& full_name, const std::wstring& ticket_no, const std::wstring& category) {
        if (full_name.empty()) {
            return false;
        }
        const std::wstring wsql =
            L"USE " + escapeSqlIdent(cfg_.database) +
            L"; INSERT INTO readers (full_name, ticket_no, reader_category, active_loans, debt_uah) "
            L"SELECT '" + escapeSqlLiteral(full_name) + L"', '" + escapeSqlLiteral(ticket_no) + L"', '" +
            escapeSqlLiteral(category.empty() ? L"Читач" : category) + L"', 0, 0.00 "
            L"WHERE NOT EXISTS (SELECT 1 FROM readers WHERE full_name = '" + escapeSqlLiteral(full_name) + L"');";

        const std::wstring err_file = makeTempPath(L"bs_reader_err.txt");
        std::wstring cmd = buildBaseMySqlPrefix() + L" -e \"" + escapeDoubleQuotes(wsql) + L"\" > \"" + err_file + L"\" 2>&1";
        const int rc = runHiddenCommand(cmd);
        const std::wstring err_txt = readUtf8File(err_file);
        DeleteFileW(err_file.c_str());

        if (rc != 0) {
            last_error_ = err_txt.empty() ? L"Помилка додавання читача в MySQL." : err_txt;
            return false;
        }
        return true;
    }

    // =====================================================================
    //  Бронювання, видача, повернення, контроль строків
    //
    //  Кожна операція — один SQL-скрипт у транзакції InnoDB:
    //    * залишок примірників зменшується умовним UPDATE (... WHERE залишок > 0),
    //      тому два екземпляри програми не можуть видати останній примірник;
    //    * бронь блокується через SELECT ... FOR UPDATE, тому її не можна
    //      підтвердити двічі;
    //    * дата повернення рахується на сервері (CURDATE()), а не на годиннику клієнта.
    // =====================================================================

    LoanOpOutcome reserveItem(
        const std::wstring& reader_name,
        const std::wstring& section_name,
        const std::wstring& item_title
    ) {
        if (reader_name.empty() || section_name.empty() || item_title.empty()) {
            return LoanOpOutcome{};
        }
        const std::wstring r = escapeSqlLiteral(reader_name);
        const std::wstring s = escapeSqlLiteral(section_name);
        const std::wstring t = escapeSqlLiteral(item_title);

        std::wstring sql = ddlReservations();
        sql += L"SET @stock = (SELECT " + qtyExpr() + L" FROM section_records "
               L"WHERE section_name = '" + s + L"' AND field1 = '" + t + L"' ORDER BY id LIMIT 1);\n";
        sql += L"SET @dup = (SELECT COUNT(*) FROM reader_reservations "
               L"WHERE reader_name = '" + r + L"' AND item_title = '" + t + L"' AND status = 'Зарезервовано');\n";
        sql += L"INSERT INTO reader_reservations (reader_name, item_type, item_title, status)\n"
               L"SELECT '" + r + L"', '" + s + L"', '" + t + L"', 'Зарезервовано' FROM DUAL "
               L"WHERE IFNULL(@stock, 0) > 0 AND @dup = 0;\n";
        sql += L"SELECT 'RESULT', IF(IFNULL(@stock, 0) <= 0, 'NO_STOCK', IF(@dup > 0, 'DUPLICATE', 'OK')), '', '', 1;\n";
        return runOutcomeScript(sql, L"bs_reserve");
    }

    // Бібліотекар / адміністратор підтверджує бронь: примірник «падає» на читача.
    LoanOpOutcome confirmReservation(int reservation_id, int days_count, const std::wstring& operator_user) {
        if (reservation_id <= 0) {
            return LoanOpOutcome{};
        }
        return runOutcomeScript(
            buildIssueScript(reservation_id, L"", L"", L"", days_count, operator_user),
            L"bs_confirm"
        );
    }

    // Пряма видача без попередньої броні (кнопка «Видати»).
    LoanOpOutcome issueItem(
        const std::wstring& section_name,
        const std::wstring& item_title,
        const std::wstring& reader_name,
        int days_count,
        const std::wstring& operator_user
    ) {
        if (section_name.empty() || item_title.empty() || reader_name.empty()) {
            return LoanOpOutcome{};
        }
        return runOutcomeScript(
            buildIssueScript(0, section_name, item_title, reader_name, days_count, operator_user),
            L"bs_issue"
        );
    }

    // Повернення. Якщо reader_name порожній — повертається найстаріша активна видача цієї позиції.
    LoanOpOutcome returnItem(
        const std::wstring& section_name,
        const std::wstring& item_title,
        const std::wstring& reader_name,
        const std::wstring& operator_user
    ) {
        if (item_title.empty()) {
            return LoanOpOutcome{};
        }
        const std::wstring r = escapeSqlLiteral(reader_name);
        const std::wstring s = escapeSqlLiteral(section_name);
        const std::wstring t = escapeSqlLiteral(item_title);
        const std::wstring op = escapeSqlLiteral(operator_user);

        std::wstring sql = ddlLoans();
        sql += L"SET @l_id = NULL, @l_type = NULL, @l_reader = NULL, @s_ok = 0;\n";
        sql += L"START TRANSACTION;\n";
        sql += L"SELECT id, item_type, reader_name INTO @l_id, @l_type, @l_reader FROM item_loans "
               L"WHERE status = 'Видано' AND item_title = '" + t + L"'";
        if (!section_name.empty()) {
            sql += L" AND item_type = '" + s + L"'";
        }
        if (!reader_name.empty()) {
            sql += L" AND reader_name = '" + r + L"'";
        }
        sql += L" ORDER BY id ASC LIMIT 1 FOR UPDATE;\n";
        sql += L"UPDATE item_loans SET status = 'Повернено' WHERE id = @l_id;\n";
        // Порядок присвоєнь важливий: field4 розраховується зі старого значення.
        sql += L"UPDATE section_records SET "
               L"field4 = TRIM(CONCAT(" + qtyExpr() + L" + 1, ' ', " + qtySuffixExpr() + L")), "
               L"field5 = IF(section_name = 'Книги', 'Доступно', 'Медіатека'), "
               L"updated_by = '" + op + L"' "
               L"WHERE @l_id IS NOT NULL AND section_name = @l_type AND field1 = '" + t + L"' ORDER BY id LIMIT 1;\n";
        sql += L"SET @s_ok = ROW_COUNT();\n";
        sql += L"UPDATE readers SET active_loans = GREATEST(active_loans - 1, 0) WHERE full_name = @l_reader;\n";
        sql += L"COMMIT;\n";
        sql += L"SELECT 'RESULT', IF(@l_id IS NULL, 'NO_LOAN', 'OK'), '', IFNULL(@l_reader, ''), IF(@s_ok >= 1, 1, 0);\n";
        return runOutcomeScript(sql, L"bs_return");
    }

    LoanOpOutcome cancelReservation(int reservation_id) {
        if (reservation_id <= 0) {
            return LoanOpOutcome{};
        }
        std::wstring sql = ddlReservations();
        sql += L"UPDATE reader_reservations SET status = 'Скасовано' "
               L"WHERE id = " + std::to_wstring(reservation_id) + L" AND status = 'Зарезервовано';\n";
        sql += L"SET @n = ROW_COUNT();\n";
        sql += L"SELECT 'RESULT', IF(@n = 1, 'OK', 'NO_RESERVATION'), '', '', 1;\n";
        return runOutcomeScript(sql, L"bs_cancel");
    }

    // =====================================================================
    //  Паролі читачів (таблиця readers: password_salt, password_hash)
    //  Хеш = SHA-256(сіль + ":" + пароль). Перевірка виконується в програмі:
    //  пароль не потрапляє ні в SQL-скрипти, ні в журнал.
    // =====================================================================

    // Створює колонки паролів, якщо їх ще немає, і задає початковий пароль 1234
    // усім читачам, у яких пароля нема. Виконується один раз за сеанс підключення.
    // Потрібне право ALTER (один раз); інакше колонки створює schema_v8.sql.
    bool ensureReaderCredentialColumns() {
        if (credentials_ready_) {
            return true;
        }
        const std::wstring sql = LR"SQL(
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
UPDATE readers SET password_salt = SUBSTRING(MD5(CONCAT(RAND(), id, full_name)), 1, 16) WHERE password_salt = '';
UPDATE readers SET password_hash = SHA2(CONCAT(password_salt, ':', '1234'), 256) WHERE password_hash = '';
)SQL";
        std::wstring out;
        if (!runScript(sql, L"bs_credcols", out)) {
            return false;
        }
        credentials_ready_ = true;
        return true;
    }

    // found=false — читача немає в базі (тоді діє локальне сховище програми).
    bool fetchReaderCredential(const std::wstring& reader_name, bool& found, std::wstring& salt, std::wstring& hash) {
        found = false;
        salt.clear();
        hash.clear();
        if (!ensureReaderCredentialColumns()) {
            return false;
        }
        const std::wstring sql =
            L"SELECT 'CRED', password_salt, password_hash FROM readers WHERE full_name = '" +
            escapeSqlLiteral(reader_name) + L"' LIMIT 1;\n";
        std::wstring raw;
        if (!runScript(sql, L"bs_credget", raw)) {
            return false;
        }
        for (const auto& line : splitLines(raw)) {
            if (line.rfind(L"CRED\t", 0) != 0) {
                continue;
            }
            const auto c = splitTab(line);
            if (c.size() >= 3) {
                found = true;
                salt = c[1];
                hash = c[2];
            }
            break;
        }
        return true;
    }

    CredResult setReaderCredential(const std::wstring& reader_name, const std::wstring& salt, const std::wstring& hash) {
        if (reader_name.empty() || salt.empty() || hash.empty()) {
            return CredResult::Error;
        }
        if (!ensureReaderCredentialColumns()) {
            return CredResult::Error;
        }
        const std::wstring n = escapeSqlLiteral(reader_name);
        const std::wstring sql =
            L"UPDATE readers SET password_salt = '" + escapeSqlLiteral(salt) + L"', password_hash = '" +
            escapeSqlLiteral(hash) + L"' WHERE full_name = '" + n + L"';\n"
            L"SELECT 'RESULT', IF(EXISTS(SELECT 1 FROM readers WHERE full_name = '" + n + L"'), 'OK', 'NO_READER');\n";
        std::wstring raw;
        if (!runScript(sql, L"bs_credset", raw)) {
            return CredResult::Error;
        }
        for (const auto& line : splitLines(raw)) {
            if (line.rfind(L"RESULT\tOK", 0) == 0) {
                return CredResult::Ok;
            }
            if (line.rfind(L"RESULT\tNO_READER", 0) == 0) {
                return CredResult::NoReader;
            }
        }
        last_error_ = raw.empty() ? L"MySQL не повернув результат операції." : raw;
        return CredResult::Error;
    }

    // Усі позиції «на руках» разом із кількістю днів прострочення (контроль строків).
    bool fetchActiveLoans(std::vector<RemoteLoan>& out) {
        out.clear();
        std::wstring sql = ddlLoans();
        // Строк повернення може бути як дд.мм.рррр (пише програма), так і рррр-мм-дд (демо-дані).
        const std::wstring due_parsed =
            L"COALESCE(STR_TO_DATE(due_date, '%d.%m.%Y'), STR_TO_DATE(due_date, '%Y-%m-%d'))";
        sql += L"SELECT 'ROW', id, reader_name, item_type, item_title, "
               L"IFNULL(DATE_FORMAT(" + due_parsed + L", '%d.%m.%Y'), due_date), issued_by, "
               L"IFNULL(DATEDIFF(CURDATE(), " + due_parsed + L"), 0) "
               L"FROM item_loans WHERE status = 'Видано' ORDER BY 8 DESC, id ASC;\n";
        std::wstring raw;
        if (!runScript(sql, L"bs_loans", raw)) {
            return false;
        }
        for (const auto& line : splitLines(raw)) {
            if (line.rfind(L"ROW\t", 0) != 0) {
                continue;
            }
            const auto c = splitTab(line);
            if (c.size() < 8) {
                continue;
            }
            RemoteLoan l{};
            l.id = _wtoi(c[1].c_str());
            l.reader_name = c[2];
            l.item_type = c[3];
            l.item_title = c[4];
            l.due_date = c[5];
            l.issued_by = c[6];
            l.days_overdue = _wtoi(c[7].c_str());
            out.push_back(l);
        }
        return true;
    }

    // Заявки читачів, що очікують підтвердження.
    bool fetchReservations(std::vector<RemoteReservation>& out) {
        out.clear();
        std::wstring sql = ddlReservations();
        sql += L"SELECT 'ROW', id, reader_name, item_type, item_title, DATE_FORMAT(created_at, '%d.%m.%Y %H:%i') "
               L"FROM reader_reservations WHERE status = 'Зарезервовано' ORDER BY id ASC;\n";
        std::wstring raw;
        if (!runScript(sql, L"bs_resv", raw)) {
            return false;
        }
        for (const auto& line : splitLines(raw)) {
            if (line.rfind(L"ROW\t", 0) != 0) {
                continue;
            }
            const auto c = splitTab(line);
            if (c.size() < 6) {
                continue;
            }
            RemoteReservation r{};
            r.id = _wtoi(c[1].c_str());
            r.reader_name = c[2];
            r.item_type = c[3];
            r.item_title = c[4];
            r.created_at = c[5];
            out.push_back(r);
        }
        return true;
    }

    static void parseReaderLines(const std::wstring& raw, std::vector<RemoteReaderEntry>& out) {
        out.clear();
        size_t pos = 0;
        while (pos < raw.size()) {
            size_t eol = raw.find(L'\n', pos);
            if (eol == std::wstring::npos) {
                eol = raw.size();
            }
            std::wstring line = raw.substr(pos, eol - pos);
            if (!line.empty() && line.back() == L'\r') {
                line.pop_back();
            }
            pos = (eol < raw.size()) ? eol + 1 : raw.size();
            if (line.empty()) {
                continue;
            }
            const auto cols = splitTab(line);
            if (cols.size() >= 2) {
                RemoteReaderEntry entry{};
                entry.id = _wtoi(cols[0].c_str());
                entry.full_name = cols[1];
                entry.ticket_no = cols.size() > 2 ? cols[2] : L"";
                entry.reader_category = cols.size() > 3 ? cols[3] : L"Читач";
                entry.active_loans = cols.size() > 4 ? _wtoi(cols[4].c_str()) : 0;
                entry.debt_uah = cols.size() > 5 ? cols[5] : L"0.00";
                if (!entry.full_name.empty()) {
                    out.push_back(entry);
                }
            }
        }
    }

    static void parseRecordLines(const std::wstring& raw, std::vector<RemoteRowRecord>& out) {
        out.clear();
        size_t pos = 0;
        while (pos < raw.size()) {
            size_t eol = raw.find(L'\n', pos);
            if (eol == std::wstring::npos) {
                eol = raw.size();
            }
            std::wstring line = raw.substr(pos, eol - pos);
            if (!line.empty() && line.back() == L'\r') {
                line.pop_back();
            }
            pos = (eol < raw.size()) ? eol + 1 : raw.size();
            if (line.empty()) {
                continue;
            }
            const auto cols = splitTab(line);
            if (cols.size() >= 7) {
                RemoteRowRecord rec{};
                rec.id = _wtoi(cols[0].c_str());
                rec.section_name = cols[1];
                rec.field1 = cols[2];
                rec.field2 = cols[3];
                rec.field3 = cols[4];
                rec.field4 = cols[5];
                rec.field5 = cols[6];
                rec.updated_by = cols.size() > 7 ? cols[7] : L"";
                rec.updated_at = cols.size() > 8 ? cols[8] : L"";
                out.push_back(rec);
            }
        }
    }

    static std::string buildSchemaSqlUtf8() {
        return
            "CREATE DATABASE IF NOT EXISTS biblio_service_v8 CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;\n"
            "USE biblio_service_v8;\n"
            "CREATE TABLE IF NOT EXISTS readers (\n"
            "    id INT AUTO_INCREMENT PRIMARY KEY,\n"
            "    full_name VARCHAR(200) NOT NULL UNIQUE,\n"
            "    ticket_no VARCHAR(40) NOT NULL DEFAULT '',\n"
            "    reader_category VARCHAR(80) NOT NULL DEFAULT 'Читач',\n"
            "    active_loans INT NOT NULL DEFAULT 0,\n"
            "    debt_uah DECIMAL(10,2) NOT NULL DEFAULT 0.00,\n"
            "    password_salt VARCHAR(32) NOT NULL DEFAULT '',\n"
            "    password_hash VARCHAR(64) NOT NULL DEFAULT ''\n"
            ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;\n"
            "INSERT IGNORE INTO readers (id, full_name, ticket_no, reader_category, active_loans, debt_uah) VALUES\n"
            "  (1, 'Коваленко Олена Сергіївна', '№1042', 'Студент', 2, 0.00),\n"
            "  (2, 'Мельник Ігор Володимирович', '№1089', 'Викладач', 3, 0.00),\n"
            "  (3, 'Ткаченко Марія Петрівна', '№1115', 'Читач', 1, 15.00);\n"
            "CREATE TABLE IF NOT EXISTS section_records (\n"
            "    id INT AUTO_INCREMENT PRIMARY KEY,\n"
            "    section_name VARCHAR(64) NOT NULL,\n"
            "    field1 VARCHAR(255) NOT NULL,\n"
            "    field2 VARCHAR(255) NOT NULL DEFAULT '',\n"
            "    field3 VARCHAR(255) NOT NULL DEFAULT '',\n"
            "    field4 VARCHAR(255) NOT NULL DEFAULT '',\n"
            "    field5 VARCHAR(255) NOT NULL DEFAULT '',\n"
            "    updated_by VARCHAR(200) NOT NULL DEFAULT 'адмін',\n"
            "    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,\n"
            "    INDEX idx_section_name (section_name)\n"
            ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;\n"
            "CREATE TABLE IF NOT EXISTS item_loans (\n"
            "    id INT AUTO_INCREMENT PRIMARY KEY,\n"
            "    item_type VARCHAR(32) NOT NULL,\n"
            "    item_record_id INT NOT NULL DEFAULT 0,\n"
            "    item_title VARCHAR(255) NOT NULL,\n"
            "    reader_name VARCHAR(200) NOT NULL,\n"
            "    days_count INT NOT NULL DEFAULT 14,\n"
            "    due_date VARCHAR(32) NOT NULL DEFAULT '',\n"
            "    status VARCHAR(32) NOT NULL DEFAULT 'Видано',\n"
            "    issued_by VARCHAR(200) NOT NULL DEFAULT 'адмін',\n"
            "    issued_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP\n"
            ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;\n"
            "CREATE TABLE IF NOT EXISTS reader_reservations (\n"
            "    id INT AUTO_INCREMENT PRIMARY KEY,\n"
            "    reader_name VARCHAR(200) NOT NULL,\n"
            "    item_type VARCHAR(32) NOT NULL DEFAULT 'Книги',\n"
            "    item_title VARCHAR(255) NOT NULL,\n"
            "    status VARCHAR(32) NOT NULL DEFAULT 'Зарезервовано',\n"
            "    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP\n"
            ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;\n";
    }

private:
    MySqlConfig cfg_;
    bool credentials_ready_{false};   // колонки паролів у readers перевірено / створено
    bool connected_{false};
    std::wstring last_error_;

    // ---- Допоміжні засоби для SQL-скриптів ----

    static std::wstring ddlLoans() {
        return LR"SQL(CREATE TABLE IF NOT EXISTS item_loans (
    id INT AUTO_INCREMENT PRIMARY KEY,
    item_type VARCHAR(32) NOT NULL,
    item_record_id INT NOT NULL DEFAULT 0,
    item_title VARCHAR(255) NOT NULL,
    reader_name VARCHAR(200) NOT NULL,
    days_count INT NOT NULL DEFAULT 14,
    due_date VARCHAR(32) NOT NULL DEFAULT '',
    status VARCHAR(32) NOT NULL DEFAULT 'Видано',
    issued_by VARCHAR(200) NOT NULL DEFAULT 'адмін',
    issued_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
)SQL";
    }

    static std::wstring ddlReservations() {
        return LR"SQL(CREATE TABLE IF NOT EXISTS reader_reservations (
    id INT AUTO_INCREMENT PRIMARY KEY,
    reader_name VARCHAR(200) NOT NULL,
    item_type VARCHAR(32) NOT NULL DEFAULT 'Книги',
    item_title VARCHAR(255) NOT NULL,
    status VARCHAR(32) NOT NULL DEFAULT 'Зарезервовано',
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
)SQL";
    }

    // Кількість примірників із поля field4 («5 прим.», «3 од.»): ведучі цифри або 0.
    static std::wstring qtyExpr() {
        return L"IFNULL(CAST(REGEXP_SUBSTR(field4, '^[0-9]+') AS UNSIGNED), 0)";
    }

    // Текст після числа («прим.», «од.»).
    static std::wstring qtySuffixExpr() {
        return L"TRIM(SUBSTRING(field4, IFNULL(CHAR_LENGTH(REGEXP_SUBSTR(field4, '^[0-9]+')), 0) + 1))";
    }

    static std::vector<std::wstring> splitLines(const std::wstring& raw) {
        std::vector<std::wstring> lines;
        size_t pos = 0;
        while (pos < raw.size()) {
            size_t eol = raw.find(L'\n', pos);
            if (eol == std::wstring::npos) {
                eol = raw.size();
            }
            std::wstring line = raw.substr(pos, eol - pos);
            if (!line.empty() && line.back() == L'\r') {
                line.pop_back();
            }
            pos = (eol < raw.size()) ? eol + 1 : raw.size();
            if (!line.empty()) {
                lines.push_back(std::move(line));
            }
        }
        return lines;
    }

    // Виконує скрипт (USE <база> додається автоматично) і повертає увесь вивід клієнта mysql.
    bool runScript(const std::wstring& body_sql, const wchar_t* tag, std::wstring& out_text) {
        out_text.clear();
        const std::wstring sql_file = makeTempPath((std::wstring(tag) + L"_sql").c_str());
        const std::wstring out_file = makeTempPath((std::wstring(tag) + L"_out").c_str());
        const std::wstring wsql = L"USE " + escapeSqlIdent(cfg_.database) + L";\nSET NAMES utf8mb4;\n" + body_sql;

        if (!writeUtf8File(sql_file, wideToUtf8(wsql))) {
            last_error_ = L"Не вдалося сформувати тимчасовий SQL-скрипт.";
            return false;
        }
        const std::wstring cmd = buildBaseMySqlPrefix() + L" -N -B < \"" + sql_file + L"\" > \"" + out_file + L"\" 2>&1";
        const int rc = runHiddenCommand(cmd);
        out_text = readUtf8File(out_file);
        DeleteFileW(sql_file.c_str());
        DeleteFileW(out_file.c_str());

        if (rc != 0) {
            last_error_ = out_text.empty() ? L"Помилка виконання запиту до MySQL." : out_text;
            return false;
        }
        connected_ = true;
        last_error_.clear();
        return true;
    }

    // Скрипт операції закінчується рядком: RESULT <код> <дата повернення> <читач> <1|0 — залишок оновлено>
    LoanOpOutcome runOutcomeScript(const std::wstring& body_sql, const wchar_t* tag) {
        LoanOpOutcome outcome{};
        std::wstring out;
        if (!runScript(body_sql, tag, out)) {
            return outcome;
        }
        for (const auto& line : splitLines(out)) {
            if (line.rfind(L"RESULT\t", 0) != 0) {
                continue;
            }
            const auto c = splitTab(line);
            const std::wstring code = c.size() > 1 ? c[1] : L"";
            outcome.due_date = c.size() > 2 ? c[2] : L"";
            outcome.reader_name = c.size() > 3 ? c[3] : L"";
            outcome.stock_updated = !(c.size() > 4 && c[4] == L"0");
            if (code == L"OK") {
                outcome.result = LoanOpResult::Ok;
            } else if (code == L"NO_RESERVATION") {
                outcome.result = LoanOpResult::NoReservation;
            } else if (code == L"NO_STOCK") {
                outcome.result = LoanOpResult::NoStock;
            } else if (code == L"NO_LOAN") {
                outcome.result = LoanOpResult::NoLoan;
            } else if (code == L"DUPLICATE") {
                outcome.result = LoanOpResult::Duplicate;
            }
            return outcome;
        }
        last_error_ = out.empty() ? L"MySQL не повернув результат операції." : out;
        return outcome;
    }

    // Видача: або за бронню (reservation_id > 0), або пряма (за назвою розділу, виданням і читачем).
    std::wstring buildIssueScript(
        int reservation_id,
        const std::wstring& section_name,
        const std::wstring& item_title,
        const std::wstring& reader_name,
        int days_count,
        const std::wstring& operator_user
    ) const {
        const int safe_days = (days_count > 0 && days_count <= 365) ? days_count : 14;
        const std::wstring days = std::to_wstring(safe_days);
        const std::wstring due_expr =
            L"DATE_FORMAT(DATE_ADD(CURDATE(), INTERVAL " + days + L" DAY), '%d.%m.%Y')";
        const std::wstring op = escapeSqlLiteral(operator_user);

        std::wstring sql = ddlLoans() + ddlReservations();
        sql += L"SET @r_name = NULL, @r_type = NULL, @r_title = NULL, @stock_id = NULL, @stock_ok = 0;\n";
        sql += L"START TRANSACTION;\n";
        if (reservation_id > 0) {
            sql += L"SELECT reader_name, item_type, item_title INTO @r_name, @r_type, @r_title "
                   L"FROM reader_reservations WHERE id = " + std::to_wstring(reservation_id) +
                   L" AND status = 'Зарезервовано' FOR UPDATE;\n";
        } else {
            sql += L"SET @r_name = '" + escapeSqlLiteral(reader_name) + L"', @r_type = '" +
                   escapeSqlLiteral(section_name) + L"', @r_title = '" + escapeSqlLiteral(item_title) + L"';\n";
        }
        sql += L"SELECT id INTO @stock_id FROM section_records "
               L"WHERE section_name = @r_type AND field1 = @r_title ORDER BY id LIMIT 1 FOR UPDATE;\n";
        // Порядок присвоєнь важливий: field5 розраховується зі старого значення field4.
        sql += L"UPDATE section_records SET "
               L"field5 = IF(" + qtyExpr() + L" <= 1, 'Видано', field5), "
               L"field4 = TRIM(CONCAT(" + qtyExpr() + L" - 1, ' ', " + qtySuffixExpr() + L")), "
               L"updated_by = '" + op + L"' "
               L"WHERE id = @stock_id AND " + qtyExpr() + L" > 0;\n";
        sql += L"SET @stock_ok = ROW_COUNT();\n";
        sql += L"INSERT INTO item_loans (item_type, item_record_id, item_title, reader_name, days_count, due_date, status, issued_by)\n"
               L"SELECT @r_type, IFNULL(@stock_id, 0), @r_title, @r_name, " + days + L", " + due_expr +
               L", 'Видано', '" + op + L"' FROM DUAL WHERE @stock_ok = 1;\n";
        sql += L"UPDATE readers SET active_loans = active_loans + 1 WHERE @stock_ok = 1 AND full_name = @r_name;\n";
        if (reservation_id > 0) {
            sql += L"UPDATE reader_reservations SET status = 'Видано' WHERE id = " +
                   std::to_wstring(reservation_id) + L" AND @stock_ok = 1;\n";
        }
        sql += L"COMMIT;\n";
        sql += L"SELECT 'RESULT', IF(@r_name IS NULL, 'NO_RESERVATION', IF(@stock_ok = 1, 'OK', 'NO_STOCK')), " +
               due_expr + L", IFNULL(@r_name, ''), 1;\n";
        return sql;
    }

    static std::wstring resolveMySqlExecutable(const std::wstring& configured) {
        if (!configured.empty() && configured != L"mysql" && configured != L"mysql.exe") {
            if (GetFileAttributesW(configured.c_str()) != INVALID_FILE_ATTRIBUTES) {
                return configured;
            }
        }
        const wchar_t* candidates[] = {
            L"C:\\Program Files\\MySQL\\MySQL Server 9.1\\bin\\mysql.exe",
            L"C:\\Program Files\\MySQL\\MySQL Server 9.0\\bin\\mysql.exe",
            L"C:\\Program Files\\MySQL\\MySQL Server 8.4\\bin\\mysql.exe",
            L"C:\\Program Files\\MySQL\\MySQL Server 8.0\\bin\\mysql.exe",
            L"C:\\Program Files (x86)\\MySQL\\MySQL Server 8.0\\bin\\mysql.exe",
            L"C:\\xampp\\mysql\\bin\\mysql.exe",
            L"C:\\laragon\\bin\\mysql\\mysql-8.0.30-winx64\\bin\\mysql.exe"
        };
        for (const wchar_t* c : candidates) {
            if (GetFileAttributesW(c) != INVALID_FILE_ATTRIBUTES) {
                return c;
            }
        }
        return configured.empty() ? L"mysql" : configured;
    }

    std::wstring buildBaseMySqlPrefix() const {
        const std::wstring exe_path = resolveMySqlExecutable(cfg_.mysql_exe);
        std::wstring cmd = L"\"";
        cmd += exe_path;
        cmd += L"\" --default-character-set=utf8mb4 -h ";
        cmd += quoteArg(cfg_.host);
        cmd += L" -P ";
        cmd += quoteArg(cfg_.port);
        cmd += L" -u ";
        cmd += quoteArg(cfg_.db_user);
        if (!cfg_.db_password.empty()) {
            cmd += L" -p";
            cmd += quoteArg(cfg_.db_password);
        }
        return cmd;
    }

    static std::wstring quoteArg(const std::wstring& s) {
        std::wstring out = L"\"";
        for (wchar_t ch : s) {
            if (ch == L'"') {
                out += L"\\\"";
            } else {
                out.push_back(ch);
            }
        }
        out += L"\"";
        return out;
    }

    static std::wstring escapeDoubleQuotes(const std::wstring& s) {
        std::wstring out;
        out.reserve(s.size());
        for (wchar_t ch : s) {
            if (ch == L'"') {
                out += L"\\\"";
            } else {
                out.push_back(ch);
            }
        }
        return out;
    }

    static std::wstring escapeSqlLiteral(const std::wstring& s) {
        std::wstring out;
        out.reserve(s.size());
        for (wchar_t ch : s) {
            if (ch == L'\'') {
                out += L"''";
            } else if (ch == L'\\') {
                out += L"\\\\";
            } else {
                out.push_back(ch);
            }
        }
        return out;
    }

    static std::wstring escapeSqlIdent(const std::wstring& ident) {
        std::wstring clean;
        for (wchar_t ch : ident) {
            if ((ch >= L'a' && ch <= L'z') ||
                (ch >= L'A' && ch <= L'Z') ||
                (ch >= L'0' && ch <= L'9') ||
                ch == L'_') {
                clean.push_back(ch);
            }
        }
        if (clean.empty()) {
            clean = L"biblio_service_v8";
        }
        return L"`" + clean + L"`";
    }

    static std::vector<std::wstring> splitTab(const std::wstring& line) {
        std::vector<std::wstring> parts;
        size_t start = 0;
        while (start <= line.size()) {
            size_t tab = line.find(L'\t', start);
            if (tab == std::wstring::npos) {
                parts.push_back(line.substr(start));
                break;
            }
            parts.push_back(line.substr(start, tab - start));
            start = tab + 1;
        }
        return parts;
    }

    static std::wstring makeTempPath(const wchar_t* prefix) {
        wchar_t dir[MAX_PATH]{};
        GetTempPathW(MAX_PATH, dir);
        wchar_t buf[MAX_PATH * 2]{};
        swprintf_s(buf, L"%s%s_%lu_%lu.tmp", dir, prefix, GetCurrentProcessId(), GetCurrentThreadId());
        return buf;
    }

    static std::string wideToUtf8(const std::wstring& w) {
        if (w.empty()) {
            return {};
        }
        const int needed = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
        if (needed <= 0) {
            return {};
        }
        std::string out(static_cast<size_t>(needed), '\0');
        WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), needed, nullptr, nullptr);
        return out;
    }

    static std::wstring utf8ToWide(const std::string& s) {
        if (s.empty()) {
            return {};
        }
        const int needed = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
        if (needed <= 0) {
            return {};
        }
        std::wstring out(static_cast<size_t>(needed), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), needed);
        return out;
    }

    static bool writeUtf8File(const std::wstring& path, const std::string& utf8_data) {
        HANDLE hFile = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hFile == INVALID_HANDLE_VALUE) {
            return false;
        }
        DWORD written = 0;
        const BOOL ok = WriteFile(hFile, utf8_data.data(), static_cast<DWORD>(utf8_data.size()), &written, nullptr);
        CloseHandle(hFile);
        return ok && written == static_cast<DWORD>(utf8_data.size());
    }

    static std::wstring readUtf8File(const std::wstring& path) {
        HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hFile == INVALID_HANDLE_VALUE) {
            return {};
        }
        LARGE_INTEGER sz{};
        if (!GetFileSizeEx(hFile, &sz) || sz.QuadPart <= 0 || sz.QuadPart > 16 * 1024 * 1024) {
            CloseHandle(hFile);
            return {};
        }
        std::string buf(static_cast<size_t>(sz.QuadPart), '\0');
        DWORD read_bytes = 0;
        ReadFile(hFile, buf.data(), static_cast<DWORD>(buf.size()), &read_bytes, nullptr);
        CloseHandle(hFile);
        buf.resize(read_bytes);
        return utf8ToWide(buf);
    }

    static int runHiddenCommand(const std::wstring& cmd_line) {
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;

        PROCESS_INFORMATION pi{};
        std::wstring mutable_cmd = L"cmd.exe /S /C \"" + cmd_line + L"\"";
        const BOOL created = CreateProcessW(
            nullptr,
            mutable_cmd.data(),
            nullptr,
            nullptr,
            FALSE,
            CREATE_NO_WINDOW,
            nullptr,
            nullptr,
            &si,
            &pi
        );
        if (!created) {
            return -1;
        }
        WaitForSingleObject(pi.hProcess, 15000);
        DWORD exit_code = 1;
        GetExitCodeProcess(pi.hProcess, &exit_code);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return static_cast<int>(exit_code);
    }
};

} // namespace biblioservice::db

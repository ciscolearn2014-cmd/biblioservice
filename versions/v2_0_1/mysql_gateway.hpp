#pragma once
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <cstdlib>

#if defined(HAVE_MYSQL_C_API)
 #include <mysql.h>
#endif

namespace Biblio {

constexpr double kPriceCopyPerPage = 2.50;
constexpr double kPriceLaminationPerSheet = 15.00;
constexpr double kPriceInternetPerMinute = 0.50;

inline double roundAmount(double value) {
 return std::round(value * 100.0) / 100.0;
}

struct BookRecord {
 int id = 0;
 std::string invNumber;
 std::string title;
 std::string author;
 std::string genre;
 int totalQty = 1;
 int availableQty = 1;
 int loansCount = 0;
};

struct MediaRecord {
 int id = 0;
 std::string kind; // CD | Video | Audio
 std::string invNumber;
 std::string title;
 std::string creator;
 int totalQty = 1;
 int availableQty = 1;
 int loansCount = 0;
};

struct ConferenceRecord {
 int id = 0;
 std::string title;
 std::string hallName;
 std::string eventDate;
 int capacity = 50;
 int registeredCount = 0;
};

struct ServiceRecord {
 std::string kind;
 std::string readerCard;
 int units = 1;
 double unitPrice = 0.0;
 double totalAmount = 0.0;
};

struct DbConnectionConfig {
 std::string host = "127.0.0.1";
 unsigned int port = 3306;
 std::string database = "biblio_service";
 std::string user = "root";
 std::string password = "";
};

class MySqlGateway {
public:
 explicit MySqlGateway(const DbConnectionConfig& cfg): cfg_(cfg) {}

 ~MySqlGateway() {
 disconnect();
 }

 bool isConnected() const { return connected_; }
 const std::string& statusMessage() const { return statusMsg_; }

 std::string escape(const std::string& s) const {
#if defined(HAVE_MYSQL_C_API)
 if (conn_ != nullptr) {
 std::string buf(s.size() * 2 + 1, '\0');
 unsigned long n = mysql_real_escape_string(conn_, buf.data(), s.c_str(), static_cast<unsigned long>(s.size()));
 buf.resize(n);
 return buf;
 }
#endif
 std::string out;
 out.reserve(s.size() * 2);
 for (char c: s) {
 if (c == '\'' || c == '\\' || c == '"') out.push_back('\\');
 out.push_back(c);
 }
 return out;
 }

 bool connect() {
#if defined(HAVE_MYSQL_C_API)
 if (connected_) return true;
 conn_ = mysql_init(nullptr);
 if (!conn_) {
 statusMsg_ = "MySQL client initialization failed";
 return false;
 }
 mysql_options(conn_, MYSQL_SET_CHARSET_NAME, "utf8mb4");
 if (mysql_real_connect(conn_, cfg_.host.c_str(), cfg_.user.c_str(),
 cfg_.password.c_str(), cfg_.database.c_str(),
 cfg_.port, nullptr, 0) == nullptr) {
 statusMsg_ = std::string("MySQL connection error: ") + mysql_error(conn_);
 mysql_close(conn_);
 conn_ = nullptr;
 connected_ = false;
 return false;
 }
 connected_ = true;
 statusMsg_ = "Connected to MySQL: " + cfg_.host + ":" + std::to_string(cfg_.port) + "/" + cfg_.database;
 return true;
#else
 connected_ = false;
 statusMsg_ = "Offline mode without mysql.h (compile with /DHAVE_MYSQL_C_API and libmysql.lib for live MySQL)";
 return false;
#endif
 }

 void disconnect() {
#if defined(HAVE_MYSQL_C_API)
 if (conn_ != nullptr) {
 mysql_close(conn_);
 conn_ = nullptr;
 }
#endif
 connected_ = false;
 }

 bool runSql(const std::string& sql, std::string& errOut) {
#if defined(HAVE_MYSQL_C_API)
 if (!connected_ || conn_ == nullptr) {
 errOut = "No active MySQL connection";
 return false;
 }
 if (mysql_query(conn_, sql.c_str()) != 0) {
 errOut = mysql_error(conn_);
 return false;
 }
 return true;
#else
 (void)sql;
 errOut = statusMsg_;
 return false;
#endif
 }

 bool insertBook(const BookRecord& b, std::string& errOut) {
 std::ostringstream oss;
 oss << "INSERT INTO books (inv_number, title, author, genre, total_qty, available_qty, loans_count) VALUES ('"
 << escape(b.invNumber) << "', '" << escape(b.title) << "', '" << escape(b.author) << "', '"
 << escape(b.genre) << "', " << b.totalQty << ", " << b.availableQty << ", " << b.loansCount << ")";
 return runSql(oss.str(), errOut);
 }

 bool insertService(const ServiceRecord& s, std::string& errOut) {
 std::ostringstream oss;
 oss << std::fixed << std::setprecision(2);
 oss << "INSERT INTO extra_services (service_kind, reader_card, units_count, unit_price, total_amount) VALUES ('"
 << escape(s.kind) << "', '" << escape(s.readerCard) << "', "
 << s.units << ", " << s.unitPrice << ", " << s.totalAmount << ")";
 return runSql(oss.str(), errOut);
 }

 bool writeAudit(const std::string& user, const std::string& role, const std::string& action, const std::string& details, std::string& errOut) {
 std::ostringstream oss;
 oss << "INSERT INTO audit_log (username, role_name, action_code, details) VALUES ('"
 << escape(user) << "', '" << escape(role) << "', '" << escape(action) << "', '" << escape(details) << "')";
 return runSql(oss.str(), errOut);
 }

private:
 DbConnectionConfig cfg_;
#if defined(HAVE_MYSQL_C_API)
 MYSQL* conn_ = nullptr;
#endif
 bool connected_ = false;
 std::string statusMsg_ = "Disconnected";
};

} // namespace Biblio

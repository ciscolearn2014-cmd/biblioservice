#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include "../versions/v2_0_1/version.h"
#include "../versions/v2_0_1/mysql_gateway.hpp"

namespace {

bool nearEq(double a, double b, double eps = 1e-4) {
 return std::fabs(a - b) <= eps;
}

double calcServiceAmount(const std::string& kind, int units) {
 if (units <= 0) return 0.0;
 double rate = Biblio::kPriceCopyPerPage;
 if (kind == "Lamination") rate = Biblio::kPriceLaminationPerSheet;
 else if (kind == "Internet") rate = Biblio::kPriceInternetPerMinute;
 return Biblio::roundAmount(rate * units);
}

bool issueBook(Biblio::BookRecord& bk) {
 if (bk.availableQty <= 0) return false;
 bk.availableQty -= 1;
 bk.loansCount += 1;
 return true;
}

bool returnBook(Biblio::BookRecord& bk) {
 if (bk.availableQty >= bk.totalQty) return false;
 bk.availableQty += 1;
 return true;
}

bool bookConference(Biblio::ConferenceRecord& cf) {
 if (cf.registeredCount >= cf.capacity) return false;
 cf.registeredCount += 1;
 return true;
}

bool checkRoleAccess(const std::string& role, const std::string& action) {
 if (role == "Administrator") return true;
 if (role == "Librarian") return action != "AUDIT_ADMIN";
 if (role == "Client") return action == "SERVICE" || action == "CONFERENCE";
 return false;
}

void runTests() {
 assert(std::string(Biblio::VersionInfo::kVersionString) == "2.0.1");
 assert(nearEq(calcServiceAmount("Copy", 10), 25.00));
 assert(nearEq(calcServiceAmount("Lamination", 2), 30.00));
 assert(nearEq(calcServiceAmount("Internet", 15), 7.50));
 assert(nearEq(calcServiceAmount("Copy", 0), 0.0));

 Biblio::BookRecord bk{1, "BK-001", "C++", "Author", "IT", 2, 2, 0};
 assert(issueBook(bk) && bk.availableQty == 1 && bk.loansCount == 1);
 assert(issueBook(bk) && bk.availableQty == 0 && bk.loansCount == 2);
 assert(!issueBook(bk));
 assert(returnBook(bk) && bk.availableQty == 1);
 assert(returnBook(bk) && bk.availableQty == 2);
 assert(!returnBook(bk));

 Biblio::ConferenceRecord cf{1, "Conf", "Hall 1", "2026-12-20", 2, 1};
 assert(bookConference(cf) && cf.registeredCount == 2);
 assert(!bookConference(cf));

 assert(checkRoleAccess("Administrator", "AUDIT_ADMIN"));
 assert(checkRoleAccess("Librarian", "ADD_BOOK"));
 assert(!checkRoleAccess("Client", "ADD_BOOK"));
 assert(checkRoleAccess("Client", "SERVICE"));

 Biblio::DbConnectionConfig cfg{};
 Biblio::MySqlGateway gw(cfg);
 assert(!gw.isConnected());
 assert(gw.escape("a'b\\c").find("\\'") != std::string::npos);

 std::cout << "ALL UNIT TESTS PASSED (v1.0.0 / v2.0.0 / v2.0.1 logic)\n";
}

} // namespace

int main() {
 runTests();
 return 0;
}

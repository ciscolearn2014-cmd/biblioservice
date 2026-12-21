#pragma once
#include "version.h"
#include "mysql_gateway.hpp"
#include "credentials.hpp"
#include <windows.h>
#include <commctrl.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <string>
#include <vector>

#pragma comment(lib, "comctl32.lib")
// Візуальні стилі Windows (comctl32 v6): сучасний вигляд кнопок, вкладок, списків, підказка в полі пошуку
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace biblioservice::forms {

struct TabSectionContent;
inline TabSectionContent* getMutableSectionByName(std::vector<TabSectionContent>& sections, const std::wstring& tab_name) noexcept;

constexpr double kCopyPricePerPageUah    = 2.50;
constexpr double kLamPricePerSheetUah    = 15.00;
constexpr double kInternetPricePerMinUah = 0.50;
constexpr UINT_PTR kTimerMySqlSyncId     = 4099;

enum class Role {
    Client,
    Librarian,
    Administrator
};

enum class ReleaseVersion {
    V1_0_0,
    V2_0_0,
    V2_0_1
};

// Випуск, під який зібрано застосунок (див. version.h, BIBLIO_RELEASE).
#if BIBLIO_RELEASE == BIBLIO_RELEASE_1_0_0
constexpr ReleaseVersion kBuildRelease = ReleaseVersion::V1_0_0;
#elif BIBLIO_RELEASE == BIBLIO_RELEASE_2_0_0
constexpr ReleaseVersion kBuildRelease = ReleaseVersion::V2_0_0;
#else
constexpr ReleaseVersion kBuildRelease = ReleaseVersion::V2_0_1;
#endif

enum ControlId {
    IDC_TAB_SECTIONS     = 2001,
    IDC_EDIT_SEARCH      = 2002,
    IDC_COMBO_FILTER     = 2003,
    IDC_BTN_APPLY        = 2004,
    IDC_LIST_RECORDS     = 2005,
    IDC_STATUS_BAR       = 2006,
    IDC_EDIT_NOTES       = 2007,

    IDC_BTN_ADD          = 2101,
    IDC_BTN_EDIT         = 2102,
    IDC_BTN_DELETE       = 2103,
    IDC_BTN_REPORT       = 2104,
    IDC_BTN_ADMIN        = 2105,
    IDC_BTN_HELP         = 2106,
    IDC_BTN_ABOUT        = 2107,
    IDC_COMBO_VERSION    = 2108,
    IDC_BTN_RELOGIN      = 2109,
    IDC_BTN_MYSQL_CFG    = 2110,
    IDC_BTN_SYNC_NOW     = 2111,
    IDC_BTN_ISSUE_LOAN   = 2112,
    IDC_BTN_RETURN_LOAN  = 2113,
    IDC_BTN_READER_CARD  = 2114,
    IDC_BTN_RESERVATIONS = 2115,
    IDC_BTN_OVERDUE      = 2116,
    IDC_BTN_CHANGE_PASSWORD = 2117,
    IDC_BTN_RESET_PASSWORD  = 2118,

    IDM_EXIT             = 2201,
    IDM_FOCUS_SEARCH     = 2202,
    IDM_VER_100          = 2210,
    IDM_VER_200          = 2211,
    IDM_VER_201          = 2212,

    IDC_HELP_LIST        = 3701,
    IDC_HELP_TEXT        = 3702
};

inline std::wstring getControlTextW(HWND hDlg, int ctrl_id) {
    HWND hCtrl = GetDlgItem(hDlg, ctrl_id);
    if (!hCtrl) {
        return {};
    }
    wchar_t cls[64]{};
    if (GetClassNameW(hCtrl, cls, 64) > 0 && _wcsicmp(cls, L"COMBOBOX") == 0) {
        int cur = static_cast<int>(SendMessageW(hCtrl, CB_GETCURSEL, 0, 0));
        if (cur >= 0) {
            int len = static_cast<int>(SendMessageW(hCtrl, CB_GETLBTEXTLEN, static_cast<WPARAM>(cur), 0));
            if (len > 0) {
                std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
                int got = static_cast<int>(SendMessageW(hCtrl, CB_GETLBTEXT, static_cast<WPARAM>(cur), reinterpret_cast<LPARAM>(buf.data())));
                if (got > 0) {
                    buf.resize(static_cast<size_t>(got));
                    return buf;
                }
            }
        }
    }
    int len = GetWindowTextLengthW(hCtrl);
    if (len <= 0) {
        return {};
    }
    std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
    int got = GetWindowTextW(hCtrl, buf.data(), len + 1);
    if (got <= 0) {
        return {};
    }
    buf.resize(static_cast<size_t>(got));
    return buf;
}

struct TabRowData {
    int id{};
    std::wstring field1;
    std::wstring field2;
    std::wstring field3;
    std::wstring field4;
    std::wstring field5;
};

struct TabSectionContent {
    std::wstring tab_name;
    std::wstring col_id;
    std::wstring col1;
    std::wstring col2;
    std::wstring col3;
    std::wstring col4;
    std::wstring col5;
    std::wstring lbl_f1;
    std::wstring lbl_f2;
    std::wstring lbl_f3;
    std::wstring lbl_f4;
    std::wstring lbl_f5;
    std::wstring description;
    int min_version_index{0};
    std::vector<TabRowData> rows;
};

struct RecordDialogPayload {
    bool saved{false};
    int tab_index{0};
    std::wstring field1;
    std::wstring field2;
    std::wstring field3;
    std::wstring field4;
    std::wstring field5;
    std::wstring password;   // пароль нового читача (лише при додаванні у розділі «Читачі»)
};

struct AuthResult {
    bool authenticated{false};
    std::wstring username;
    Role role{Role::Client};
};

// Облікові дані читачів. У випусках з MySQL — таблиця readers (спільна для всіх екземплярів програми),
// у випуску 1.0.0 — пам'ять програми. Пароль адміністратора сюди не входить і не змінюється.
class CredentialService {
public:
    enum class VerifyResult { Ok, WrongPassword, NoConnection };

    void bindGateway(db::MySqlSyncGateway* gateway) noexcept { gateway_ = gateway; }
    const std::wstring& lastError() const noexcept { return last_error_; }

    VerifyResult verifyReader(const std::wstring& reader, const std::wstring& password) {
        last_error_.clear();
#if BIBLIO_FEATURE_MYSQL
        if (gateway_) {
            bool found = false;
            std::wstring salt;
            std::wstring hash;
            if (!gateway_->fetchReaderCredential(reader, found, salt, hash)) {
                last_error_ = gateway_->lastError();
                return VerifyResult::NoConnection;
            }
            if (found) {
                return auth::hashPassword(salt, password) == hash ? VerifyResult::Ok : VerifyResult::WrongPassword;
            }
        }
#endif
        return local_.verify(reader, password) ? VerifyResult::Ok : VerifyResult::WrongPassword;
    }

    // Встановлює пароль читача (перевіряє довжину). При помилці — false і lastError().
    bool setReaderPassword(const std::wstring& reader, const std::wstring& password) {
        last_error_.clear();
        if (!auth::validatePassword(password, last_error_)) {
            return false;
        }
#if BIBLIO_FEATURE_MYSQL
        if (gateway_) {
            const std::wstring salt = auth::makeSalt();
            const db::CredResult res = gateway_->setReaderCredential(reader, salt, auth::hashPassword(salt, password));
            if (res == db::CredResult::Ok) {
                return true;
            }
            if (res == db::CredResult::Error) {
                last_error_ = L"Не вдалося зберегти пароль у MySQL.\n\n" + gateway_->lastError();
                return false;
            }
            // NoReader: читача немає в базі — пароль зберігається локально
        }
#endif
        local_.set(reader, password);
        return true;
    }

private:
    db::MySqlSyncGateway* gateway_{nullptr};
    auth::ReaderCredentials local_;
    std::wstring last_error_;
};


struct LoanDialogPayload {
    bool confirmed{false};
    std::wstring reader_name;
    int days_count{14};
    std::wstring due_date;
};


// =====================================================================
//  Бронювання, видача та контроль строків
//  Усі дані беруться з MySQL і є спільними для всіх екземплярів програми.
// =====================================================================

inline void applyUiFont(HWND parent);   // визначено нижче

struct CatalogEntry {
    std::wstring section;   // «Книги» або «CD/Відео/Аудіо»
    std::wstring title;
    int available{0};
};

struct DialogAuditEntry {
    std::wstring event;
    std::wstring result;
};

struct ReaderCardItem {
    int db_id{0};
    bool reserved{false};
    std::wstring title;
    std::wstring section;
    std::wstring state_label;
    std::wstring extra_info;
    int days_overdue{0};
};

struct ReaderCardDialogState {
    db::MySqlSyncGateway* gateway{nullptr};
    std::wstring reader_name;
    std::wstring actor;
    bool is_staff{false};
    std::vector<CatalogEntry> catalog;
    std::vector<size_t> catalog_view;   // індекси записів каталогу, що відповідають пошуку
    std::vector<ReaderCardItem> items;
    std::vector<DialogAuditEntry> log;
    bool modified{false};
};

enum ReaderCardCtrlId {
    IDC_RC_LIST_ITEMS    = 3601,
    IDC_RC_COMBO_BOOKS   = 3602,
    IDC_RC_BTN_RESERVE   = 3603,
    IDC_RC_BTN_CANCEL_R  = 3604,
    IDC_RC_BTN_CONFIRM_L = 3605,
    IDC_RC_BTN_RETURN_I  = 3606,
    IDC_RC_LBL_SUMMARY   = 3607,
    IDC_RC_BTN_REFRESH   = 3608,
    IDC_RC_EDIT_SEARCH   = 3609,

    IDC_RS_LIST          = 3621,
    IDC_RS_BTN_CONFIRM   = 3622,
    IDC_RS_BTN_REJECT    = 3623,
    IDC_RS_BTN_REFRESH   = 3624,
    IDC_RS_LBL_SUMMARY   = 3625,

    IDC_OV_EDIT_QUERY    = 3631,
    IDC_OV_COMBO_SECTION = 3632,
    IDC_OV_CHK_ONLY      = 3633,
    IDC_OV_BTN_REFRESH   = 3634,
    IDC_OV_LIST          = 3635,
    IDC_OV_BTN_RETURN    = 3636,
    IDC_OV_LBL_SUMMARY   = 3637
};

inline std::wstring lowerCopyW(std::wstring v) {
    if (!v.empty()) {
        CharLowerBuffW(v.data(), static_cast<DWORD>(v.size()));
    }
    return v;
}

inline bool containsNoCaseW(const std::wstring& hay, const std::wstring& needle) {
    if (needle.empty()) {
        return true;
    }
    return lowerCopyW(hay).find(lowerCopyW(needle)) != std::wstring::npos;
}

inline std::wstring formatOverdueText(int days) {
    if (days > 0) {
        return std::to_wstring(days) + L" дн.";
    }
    if (days == 0) {
        return L"сьогодні";
    }
    return L"через " + std::to_wstring(-days) + L" дн.";
}

inline std::wstring describeLoanOpFailure(const db::LoanOpOutcome& out, const db::MySqlSyncGateway& gw) {
    switch (out.result) {
        case db::LoanOpResult::NoStock:
            return L"Немає вільних примірників.";
        case db::LoanOpResult::NoReservation:
            return L"Цю заявку вже оброблено (можливо, на іншому пристрої). Список буде оновлено.";
        case db::LoanOpResult::NoLoan:
            return L"Активну видачу не знайдено — можливо, позицію вже повернули. Список буде оновлено.";
        case db::LoanOpResult::Duplicate:
            return L"Цей читач уже зарезервував цю позицію.";
        default:
            break;
    }
    std::wstring msg = L"Операцію не виконано через помилку MySQL.";
    if (!gw.lastError().empty()) {
        msg += L"\n\n" + gw.lastError();
    }
    return msg;
}

inline void addListColumns(HWND hList, const wchar_t* const* titles, const int* widths, int count) {
    for (int c = 0; c < count; ++c) {
        LVCOLUMNW lvc{};
        lvc.mask = LVCF_TEXT | LVCF_WIDTH;
        lvc.cx = widths[c];
        lvc.pszText = const_cast<LPWSTR>(titles[c]);
        ListView_InsertColumn(hList, c, &lvc);
    }
}

inline void addListRow(HWND hList, int index, const std::vector<std::wstring>& cells) {
    LVITEMW lvi{};
    lvi.mask = LVIF_TEXT;
    lvi.iItem = index;
    lvi.pszText = const_cast<LPWSTR>(cells.front().c_str());
    const int idx = ListView_InsertItem(hList, &lvi);
    if (idx < 0) {
        return;
    }
    for (size_t c = 1; c < cells.size(); ++c) {
        ListView_SetItemText(hList, idx, static_cast<int>(c), const_cast<LPWSTR>(cells[c].c_str()));
    }
}

inline void runModalDialog(HWND parent, short cx, short cy, DLGPROC proc, LPARAM lp) {
    alignas(4) unsigned char tmpl_buf[sizeof(DLGTEMPLATE) + 16]{};
    auto* dt = reinterpret_cast<DLGTEMPLATE*>(tmpl_buf);
    dt->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    dt->cdit = 0;
    dt->cx = cx;
    dt->cy = cy;
    DialogBoxIndirectParamW(GetModuleHandleW(nullptr), dt, parent, proc, lp);
}

inline HWND makeDlgButton(HWND hDlg, int id, const wchar_t* text, int x, int y, int w, int h, bool is_default = false) {
    HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hDlg, GWLP_HINSTANCE));
    return CreateWindowExW(0, L"BUTTON", text,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | (is_default ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON),
        x, y, w, h, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
}

inline HWND makeDlgList(HWND hDlg, int id, int x, int y, int w, int h) {
    HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hDlg, GWLP_HINSTANCE));
    HWND hList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        x, y, w, h, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
    ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    return hList;
}

inline HWND makeDlgLabel(HWND hDlg, int id, int x, int y, int w, int h) {
    HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hDlg, GWLP_HINSTANCE));
    return CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
        x, y, w, h, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
}

// ---------------------------------------------------------------------
//  Картка читача
// ---------------------------------------------------------------------

inline bool reloadReaderCardItems(ReaderCardDialogState* st, std::wstring& err) {
    std::vector<db::RemoteLoan> loans;
    std::vector<db::RemoteReservation> reservations;
    if (!st->gateway->fetchActiveLoans(loans) || !st->gateway->fetchReservations(reservations)) {
        err = st->gateway->lastError();
        return false;
    }
    st->items.clear();
    for (const auto& l : loans) {
        if (l.reader_name != st->reader_name) {
            continue;
        }
        ReaderCardItem it{};
        it.db_id = l.id;
        it.title = l.item_title;
        it.section = l.item_type;
        it.days_overdue = l.days_overdue;
        it.state_label = l.days_overdue > 0 ? L"ПРОСТРОЧЕНО" : L"На руках";
        it.extra_info = L"До " + l.due_date;
        if (l.days_overdue > 0) {
            it.extra_info += L" (+" + std::to_wstring(l.days_overdue) + L" дн.)";
        }
        st->items.push_back(std::move(it));
    }
    for (const auto& r : reservations) {
        if (r.reader_name != st->reader_name) {
            continue;
        }
        ReaderCardItem it{};
        it.db_id = r.id;
        it.reserved = true;
        it.title = r.item_title;
        it.section = r.item_type;
        it.state_label = L"Зарезервовано";
        it.extra_info = L"З " + r.created_at + L" — очікує видачі";
        st->items.push_back(std::move(it));
    }
    return true;
}

inline void refreshReaderCardList(HWND hDlg, ReaderCardDialogState* st) {
    if (!st) {
        return;
    }
    HWND hList = GetDlgItem(hDlg, IDC_RC_LIST_ITEMS);
    if (hList) {
        ListView_DeleteAllItems(hList);
        for (size_t i = 0; i < st->items.size(); ++i) {
            const auto& it = st->items[i];
            addListRow(hList, static_cast<int>(i), { it.title, it.section, it.state_label, it.extra_info });
        }
    }
    size_t on_hand = 0, overdue = 0, reserved = 0;
    for (const auto& it : st->items) {
        if (it.reserved) {
            ++reserved;
        } else {
            ++on_hand;
            if (it.days_overdue > 0) {
                ++overdue;
            }
        }
    }
    wchar_t buf[200]{};
    swprintf_s(buf, L"На руках: %zu (прострочено: %zu)  |  Зарезервовано: %zu", on_hand, overdue, reserved);
    SetDlgItemTextW(hDlg, IDC_RC_LBL_SUMMARY, buf);
}

inline void reloadAndRefreshReaderCard(HWND hDlg, ReaderCardDialogState* st) {
    std::wstring err;
    if (!reloadReaderCardItems(st, err)) {
        MessageBoxW(hDlg, (L"Не вдалося оновити дані з MySQL.\n\n" + err).c_str(), L"Картка читача", MB_OK | MB_ICONWARNING);
    }
    refreshReaderCardList(hDlg, st);
}

// Каталог для бронювання фільтрується під час введення (за назвою або розділом).
inline void rebuildCatalogCombo(HWND hDlg, ReaderCardDialogState* st) {
    HWND hCombo = GetDlgItem(hDlg, IDC_RC_COMBO_BOOKS);
    if (!hCombo || !st) {
        return;
    }
    const std::wstring query = getControlTextW(hDlg, IDC_RC_EDIT_SEARCH);
    SendMessageW(hCombo, CB_RESETCONTENT, 0, 0);
    st->catalog_view.clear();
    for (size_t i = 0; i < st->catalog.size(); ++i) {
        const CatalogEntry& e = st->catalog[i];
        if (!containsNoCaseW(e.title, query) && !containsNoCaseW(e.section, query)) {
            continue;
        }
        const std::wstring line = e.title + L"  [" + e.section + L", вільно: " + std::to_wstring(e.available) + L"]";
        SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
        st->catalog_view.push_back(i);
    }
    if (!st->catalog_view.empty()) {
        SendMessageW(hCombo, CB_SETCURSEL, 0, 0);
    }
    EnableWindow(GetDlgItem(hDlg, IDC_RC_BTN_RESERVE), st->catalog_view.empty() ? FALSE : TRUE);
}

inline INT_PTR CALLBACK ReaderCardDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<ReaderCardDialogState*>(GetWindowLongPtrW(hDlg, GWLP_USERDATA));
    switch (msg) {
        case WM_INITDIALOG: {
            st = reinterpret_cast<ReaderCardDialogState*>(lParam);
            SetWindowLongPtrW(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            const std::wstring cap = L"Картка читача — " + st->reader_name +
                (st->is_staff ? L" (оператор / адміністратор)" : L" (читач)");
            SetWindowTextW(hDlg, cap.c_str());

            makeDlgLabel(hDlg, IDC_RC_LBL_SUMMARY, 14, 10, 540, 20);
            HWND hList = makeDlgList(hDlg, IDC_RC_LIST_ITEMS, 14, 34, 560, 190);
            const wchar_t* cols[4] = { L"Видання / носій", L"Розділ", L"Статус", L"Строк / примітка" };
            const int widths[4] = { 230, 90, 105, 130 };
            addListColumns(hList, cols, widths, 4);

            if (!st->is_staff) {
                HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hDlg, GWLP_HINSTANCE));
                HWND hSearch = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                    WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
                    14, 232, 440, 24, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_RC_EDIT_SEARCH)), hInst, nullptr);
                SendMessageW(hSearch, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Пошук книги чи диска за назвою…"));
                CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                    14, 262, 440, 220, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_RC_COMBO_BOOKS)), hInst, nullptr);
                makeDlgButton(hDlg, IDC_RC_BTN_RESERVE, L"Зарезервувати", 462, 261, 112, 26);
                makeDlgButton(hDlg, IDC_RC_BTN_CANCEL_R, L"Скасувати бронь", 14, 298, 140, 26);
                rebuildCatalogCombo(hDlg, st);
            } else {
                makeDlgButton(hDlg, IDC_RC_BTN_CONFIRM_L, L"Підтвердити видачу", 14, 234, 160, 28);
                makeDlgButton(hDlg, IDC_RC_BTN_RETURN_I, L"Прийняти повернення", 182, 234, 170, 28);
                makeDlgButton(hDlg, IDC_RC_BTN_CANCEL_R, L"Відхилити заявку", 360, 234, 150, 28);
            }
            makeDlgButton(hDlg, IDC_RC_BTN_REFRESH, L"Оновити", st->is_staff ? 14 : 162, st->is_staff ? 270 : 298, 100, 26);
            makeDlgButton(hDlg, IDOK, L"Закрити", 474, st->is_staff ? 268 : 298, 100, 26, true);

            applyUiFont(hDlg);
            reloadAndRefreshReaderCard(hDlg, st);
            return TRUE;
        }
        case WM_NOTIFY: {
            auto* hdr = reinterpret_cast<NMHDR*>(lParam);
            if (st && hdr && hdr->idFrom == IDC_RC_LIST_ITEMS && hdr->code == NM_CUSTOMDRAW) {
                auto* cd = reinterpret_cast<NMLVCUSTOMDRAW*>(lParam);
                LRESULT res = CDRF_DODEFAULT;
                if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) {
                    res = CDRF_NOTIFYITEMDRAW;
                } else if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                    const size_t i = static_cast<size_t>(cd->nmcd.dwItemSpec);
                    if (i < st->items.size() && st->items[i].days_overdue > 0) {
                        cd->clrText = RGB(192, 0, 0);
                    }
                }
                SetWindowLongPtrW(hDlg, DWLP_MSGRESULT, res);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            if (!st) {
                break;
            }
            const int id = LOWORD(wParam);
            if (id == IDOK || id == IDCANCEL) {
                EndDialog(hDlg, IDOK);
                return TRUE;
            }
            if (id == IDC_RC_BTN_REFRESH) {
                reloadAndRefreshReaderCard(hDlg, st);
                return TRUE;
            }

            if (id == IDC_RC_EDIT_SEARCH && HIWORD(wParam) == EN_CHANGE) {
                rebuildCatalogCombo(hDlg, st);
                return TRUE;
            }

            HWND hList = GetDlgItem(hDlg, IDC_RC_LIST_ITEMS);
            const int sel = hList ? ListView_GetNextItem(hList, -1, LVNI_SELECTED) : -1;
            const bool has_sel = sel >= 0 && sel < static_cast<int>(st->items.size());

            if (id == IDC_RC_BTN_RESERVE) {
                const int cs = static_cast<int>(SendDlgItemMessageW(hDlg, IDC_RC_COMBO_BOOKS, CB_GETCURSEL, 0, 0));
                if (cs < 0 || cs >= static_cast<int>(st->catalog_view.size())) {
                    return TRUE;
                }
                const CatalogEntry entry = st->catalog[st->catalog_view[static_cast<size_t>(cs)]];
                const auto out = st->gateway->reserveItem(st->reader_name, entry.section, entry.title);
                if (out.result == db::LoanOpResult::Ok) {
                    st->log.push_back({ L"Бронювання (" + entry.section + L"): " + entry.title + L" <- " + st->reader_name, L"Зарезервовано" });
                    st->modified = true;
                    MessageBoxW(hDlg, L"Заявку створено. Видачу підтвердить бібліотекар.", L"Бронювання", MB_OK | MB_ICONINFORMATION);
                } else {
                    MessageBoxW(hDlg, describeLoanOpFailure(out, *st->gateway).c_str(), L"Бронювання", MB_OK | MB_ICONWARNING);
                }
                reloadAndRefreshReaderCard(hDlg, st);
                return TRUE;
            }
            if (id == IDC_RC_BTN_CANCEL_R) {
                if (!has_sel || !st->items[static_cast<size_t>(sel)].reserved) {
                    MessageBoxW(hDlg, L"Оберіть зарезервовану позицію.", L"Картка читача", MB_OK | MB_ICONINFORMATION);
                    return TRUE;
                }
                const ReaderCardItem it = st->items[static_cast<size_t>(sel)];
                const auto out = st->gateway->cancelReservation(it.db_id);
                if (out.result == db::LoanOpResult::Ok) {
                    st->log.push_back({ std::wstring(st->is_staff ? L"Заявку відхилено (" : L"Бронь скасовано (") + it.section + L"): " + it.title + L" / " + st->reader_name, L"OK" });
                    st->modified = true;
                } else {
                    MessageBoxW(hDlg, describeLoanOpFailure(out, *st->gateway).c_str(), L"Картка читача", MB_OK | MB_ICONWARNING);
                }
                reloadAndRefreshReaderCard(hDlg, st);
                return TRUE;
            }
            if (id == IDC_RC_BTN_CONFIRM_L) {
                if (!has_sel || !st->items[static_cast<size_t>(sel)].reserved) {
                    MessageBoxW(hDlg, L"Оберіть зарезервовану позицію для підтвердження видачі.", L"Картка читача", MB_OK | MB_ICONINFORMATION);
                    return TRUE;
                }
                const ReaderCardItem it = st->items[static_cast<size_t>(sel)];
                const auto out = st->gateway->confirmReservation(it.db_id, 14, st->actor);
                if (out.result == db::LoanOpResult::Ok) {
                    st->log.push_back({ L"Видача за заявкою (" + it.section + L"): " + it.title + L" -> " + st->reader_name, L"До " + out.due_date });
                    st->modified = true;
                    MessageBoxW(hDlg, (L"Видано «" + it.title + L"» читачу «" + st->reader_name + L"» до " + out.due_date + L".").c_str(),
                        L"Видачу оформлено", MB_OK | MB_ICONINFORMATION);
                } else {
                    MessageBoxW(hDlg, describeLoanOpFailure(out, *st->gateway).c_str(), L"Видачу не оформлено", MB_OK | MB_ICONWARNING);
                }
                reloadAndRefreshReaderCard(hDlg, st);
                return TRUE;
            }
            if (id == IDC_RC_BTN_RETURN_I) {
                if (!has_sel || st->items[static_cast<size_t>(sel)].reserved) {
                    MessageBoxW(hDlg, L"Оберіть позицію зі статусом «На руках» або «ПРОСТРОЧЕНО».", L"Картка читача", MB_OK | MB_ICONINFORMATION);
                    return TRUE;
                }
                const ReaderCardItem it = st->items[static_cast<size_t>(sel)];
                const auto out = st->gateway->returnItem(it.section, it.title, st->reader_name, st->actor);
                if (out.result == db::LoanOpResult::Ok) {
                    st->log.push_back({ L"Повернення (" + it.section + L"): " + it.title + L" <- " + st->reader_name, L"Повернено" });
                    st->modified = true;
                } else {
                    MessageBoxW(hDlg, describeLoanOpFailure(out, *st->gateway).c_str(), L"Повернення", MB_OK | MB_ICONWARNING);
                }
                reloadAndRefreshReaderCard(hDlg, st);
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}

inline bool showReaderCardDialog(
    HWND hParent,
    db::MySqlSyncGateway& gateway,
    const std::wstring& reader_name,
    const std::wstring& actor,
    bool is_staff,
    const std::vector<CatalogEntry>& catalog,
    ReaderCardDialogState& out_state
) {
    out_state.gateway = &gateway;
    out_state.reader_name = reader_name;
    out_state.actor = actor;
    out_state.is_staff = is_staff;
    out_state.catalog = catalog;
    out_state.items.clear();
    out_state.log.clear();
    out_state.modified = false;
    runModalDialog(hParent, 395, is_staff ? 190 : 214, ReaderCardDlgProc, reinterpret_cast<LPARAM>(&out_state));
    return out_state.modified;
}

// ---------------------------------------------------------------------
//  Заявки на видачу (для оператора / адміністратора)
// ---------------------------------------------------------------------

struct ReservationsDialogState {
    db::MySqlSyncGateway* gateway{nullptr};
    std::wstring actor;
    std::vector<db::RemoteReservation> rows;
    std::vector<DialogAuditEntry>* log{nullptr};
    bool modified{false};
};

inline void reloadReservationsList(HWND hDlg, ReservationsDialogState* st) {
    if (!st->gateway->fetchReservations(st->rows)) {
        MessageBoxW(hDlg, (L"Не вдалося отримати заявки з MySQL.\n\n" + st->gateway->lastError()).c_str(),
            L"Заявки на видачу", MB_OK | MB_ICONWARNING);
    }
    HWND hList = GetDlgItem(hDlg, IDC_RS_LIST);
    if (hList) {
        ListView_DeleteAllItems(hList);
        for (size_t i = 0; i < st->rows.size(); ++i) {
            const auto& r = st->rows[i];
            addListRow(hList, static_cast<int>(i), { r.reader_name, r.item_title, r.item_type, r.created_at });
        }
    }
    const std::wstring summary = L"Заявок, що очікують видачі: " + std::to_wstring(st->rows.size());
    SetDlgItemTextW(hDlg, IDC_RS_LBL_SUMMARY, summary.c_str());
}

inline INT_PTR CALLBACK ReservationsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<ReservationsDialogState*>(GetWindowLongPtrW(hDlg, GWLP_USERDATA));
    switch (msg) {
        case WM_INITDIALOG: {
            st = reinterpret_cast<ReservationsDialogState*>(lParam);
            SetWindowLongPtrW(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            SetWindowTextW(hDlg, L"Заявки на видачу (бронювання)");
            makeDlgLabel(hDlg, IDC_RS_LBL_SUMMARY, 14, 10, 560, 20);
            HWND hList = makeDlgList(hDlg, IDC_RS_LIST, 14, 34, 580, 220);
            const wchar_t* cols[4] = { L"Читач", L"Видання / носій", L"Розділ", L"Заявка від" };
            const int widths[4] = { 170, 220, 95, 90 };
            addListColumns(hList, cols, widths, 4);
            makeDlgButton(hDlg, IDC_RS_BTN_CONFIRM, L"Підтвердити видачу", 14, 266, 160, 28);
            makeDlgButton(hDlg, IDC_RS_BTN_REJECT, L"Відхилити заявку", 182, 266, 150, 28);
            makeDlgButton(hDlg, IDC_RS_BTN_REFRESH, L"Оновити", 340, 266, 100, 28);
            makeDlgButton(hDlg, IDOK, L"Закрити", 494, 266, 100, 28, true);
            applyUiFont(hDlg);
            reloadReservationsList(hDlg, st);
            return TRUE;
        }
        case WM_COMMAND: {
            if (!st) {
                break;
            }
            const int id = LOWORD(wParam);
            if (id == IDOK || id == IDCANCEL) {
                EndDialog(hDlg, IDOK);
                return TRUE;
            }
            if (id == IDC_RS_BTN_REFRESH) {
                reloadReservationsList(hDlg, st);
                return TRUE;
            }
            if (id == IDC_RS_BTN_CONFIRM || id == IDC_RS_BTN_REJECT) {
                HWND hList = GetDlgItem(hDlg, IDC_RS_LIST);
                const int sel = hList ? ListView_GetNextItem(hList, -1, LVNI_SELECTED) : -1;
                if (sel < 0 || sel >= static_cast<int>(st->rows.size())) {
                    MessageBoxW(hDlg, L"Оберіть заявку в таблиці.", L"Заявки на видачу", MB_OK | MB_ICONINFORMATION);
                    return TRUE;
                }
                const db::RemoteReservation r = st->rows[static_cast<size_t>(sel)];
                if (id == IDC_RS_BTN_CONFIRM) {
                    const auto out = st->gateway->confirmReservation(r.id, 14, st->actor);
                    if (out.result == db::LoanOpResult::Ok) {
                        st->log->push_back({ L"Видача за заявкою (" + r.item_type + L"): " + r.item_title + L" -> " + r.reader_name, L"До " + out.due_date });
                        st->modified = true;
                        MessageBoxW(hDlg, (L"Видано «" + r.item_title + L"» читачу «" + r.reader_name + L"» до " + out.due_date + L".").c_str(),
                            L"Видачу оформлено", MB_OK | MB_ICONINFORMATION);
                    } else {
                        MessageBoxW(hDlg, describeLoanOpFailure(out, *st->gateway).c_str(), L"Видачу не оформлено", MB_OK | MB_ICONWARNING);
                    }
                } else {
                    const auto out = st->gateway->cancelReservation(r.id);
                    if (out.result == db::LoanOpResult::Ok) {
                        st->log->push_back({ L"Заявку відхилено (" + r.item_type + L"): " + r.item_title + L" / " + r.reader_name, L"OK" });
                        st->modified = true;
                    } else {
                        MessageBoxW(hDlg, describeLoanOpFailure(out, *st->gateway).c_str(), L"Заявки на видачу", MB_OK | MB_ICONWARNING);
                    }
                }
                reloadReservationsList(hDlg, st);
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}

inline bool showReservationsDialog(
    HWND hParent,
    db::MySqlSyncGateway& gateway,
    const std::wstring& actor,
    std::vector<DialogAuditEntry>& out_log
) {
    ReservationsDialogState st{};
    st.gateway = &gateway;
    st.actor = actor;
    st.log = &out_log;
    runModalDialog(hParent, 405, 205, ReservationsDlgProc, reinterpret_cast<LPARAM>(&st));
    return st.modified;
}

// ---------------------------------------------------------------------
//  Контроль строків: пошук виданих і прострочених позицій
// ---------------------------------------------------------------------

struct OverdueDialogState {
    db::MySqlSyncGateway* gateway{nullptr};
    std::wstring actor;
    bool can_return{false};
    std::wstring initial_query;
    bool initial_only_overdue{true};
    std::vector<db::RemoteLoan> all;
    std::vector<size_t> shown;      // індекси у all, що відповідають фільтру
    std::vector<DialogAuditEntry>* log{nullptr};
    bool modified{false};
};

inline void applyOverdueFilter(HWND hDlg, OverdueDialogState* st) {
    const std::wstring query = getControlTextW(hDlg, IDC_OV_EDIT_QUERY);
    const int sec_idx = static_cast<int>(SendDlgItemMessageW(hDlg, IDC_OV_COMBO_SECTION, CB_GETCURSEL, 0, 0));
    const bool only_overdue = IsDlgButtonChecked(hDlg, IDC_OV_CHK_ONLY) == BST_CHECKED;
    const wchar_t* sec_names[3] = { L"", L"Книги", L"CD/Відео/Аудіо" };

    st->shown.clear();
    HWND hList = GetDlgItem(hDlg, IDC_OV_LIST);
    if (hList) {
        ListView_DeleteAllItems(hList);
    }
    int overdue_total = 0;
    int max_days = 0;
    for (size_t i = 0; i < st->all.size(); ++i) {
        const auto& l = st->all[i];
        if (only_overdue && l.days_overdue <= 0) {
            continue;
        }
        if (sec_idx > 0 && sec_idx < 3 && l.item_type != sec_names[sec_idx]) {
            continue;
        }
        if (!containsNoCaseW(l.reader_name, query) && !containsNoCaseW(l.item_title, query)) {
            continue;
        }
        if (hList) {
            addListRow(hList, static_cast<int>(st->shown.size()),
                { l.reader_name, l.item_title, l.item_type, l.due_date, formatOverdueText(l.days_overdue) });
        }
        st->shown.push_back(i);
        if (l.days_overdue > 0) {
            ++overdue_total;
            max_days = std::max(max_days, l.days_overdue);
        }
    }
    wchar_t buf[200]{};
    swprintf_s(buf, L"Знайдено: %zu  |  з них прострочено: %d  |  найбільше прострочення: %d дн.  |  усього на руках: %zu",
        st->shown.size(), overdue_total, max_days, st->all.size());
    SetDlgItemTextW(hDlg, IDC_OV_LBL_SUMMARY, buf);
}

inline void reloadOverdueData(HWND hDlg, OverdueDialogState* st) {
    if (!st->gateway->fetchActiveLoans(st->all)) {
        MessageBoxW(hDlg, (L"Не вдалося отримати видачі з MySQL.\n\n" + st->gateway->lastError()).c_str(),
            L"Контроль строків", MB_OK | MB_ICONWARNING);
    }
    applyOverdueFilter(hDlg, st);
}

inline INT_PTR CALLBACK OverdueDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<OverdueDialogState*>(GetWindowLongPtrW(hDlg, GWLP_USERDATA));
    switch (msg) {
        case WM_INITDIALOG: {
            st = reinterpret_cast<OverdueDialogState*>(lParam);
            SetWindowLongPtrW(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            SetWindowTextW(hDlg, L"Контроль строків — прострочені видачі");
            HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hDlg, GWLP_HINSTANCE));

            HWND hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", st->initial_query.c_str(),
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                14, 10, 250, 24, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_OV_EDIT_QUERY)), hInst, nullptr);
            SendMessageW(hEdit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Читач або назва видання…"));
            HWND hCombo = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                272, 10, 160, 160, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_OV_COMBO_SECTION)), hInst, nullptr);
            SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Усі розділи"));
            SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Книги"));
            SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"CD/Відео/Аудіо"));
            SendMessageW(hCombo, CB_SETCURSEL, 0, 0);
            HWND hChk = CreateWindowExW(0, L"BUTTON", L"Лише прострочені",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                442, 12, 170, 22, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_OV_CHK_ONLY)), hInst, nullptr);
            SendMessageW(hChk, BM_SETCHECK, st->initial_only_overdue ? BST_CHECKED : BST_UNCHECKED, 0);

            HWND hList = makeDlgList(hDlg, IDC_OV_LIST, 14, 44, 600, 232);
            const wchar_t* cols[5] = { L"Читач", L"Видання / носій", L"Розділ", L"Строк", L"Прострочено" };
            const int widths[5] = { 170, 210, 90, 80, 90 };
            addListColumns(hList, cols, widths, 5);

            makeDlgLabel(hDlg, IDC_OV_LBL_SUMMARY, 14, 284, 600, 20);
            makeDlgButton(hDlg, IDC_OV_BTN_REFRESH, L"Оновити з MySQL", 14, 310, 140, 28);
            if (st->can_return) {
                makeDlgButton(hDlg, IDC_OV_BTN_RETURN, L"Прийняти повернення", 162, 310, 170, 28);
            }
            makeDlgButton(hDlg, IDOK, L"Закрити", 514, 310, 100, 28, true);

            applyUiFont(hDlg);
            reloadOverdueData(hDlg, st);
            return TRUE;
        }
        case WM_NOTIFY: {
            auto* hdr = reinterpret_cast<NMHDR*>(lParam);
            if (st && hdr && hdr->idFrom == IDC_OV_LIST && hdr->code == NM_CUSTOMDRAW) {
                auto* cd = reinterpret_cast<NMLVCUSTOMDRAW*>(lParam);
                LRESULT res = CDRF_DODEFAULT;
                if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) {
                    res = CDRF_NOTIFYITEMDRAW;
                } else if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                    const size_t i = static_cast<size_t>(cd->nmcd.dwItemSpec);
                    if (i < st->shown.size() && st->all[st->shown[i]].days_overdue > 0) {
                        cd->clrText = RGB(192, 0, 0);
                    }
                }
                SetWindowLongPtrW(hDlg, DWLP_MSGRESULT, res);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            if (!st) {
                break;
            }
            const int id = LOWORD(wParam);
            const int code = HIWORD(wParam);
            if (id == IDOK || id == IDCANCEL) {
                EndDialog(hDlg, IDOK);
                return TRUE;
            }
            if ((id == IDC_OV_EDIT_QUERY && code == EN_CHANGE) ||
                (id == IDC_OV_COMBO_SECTION && code == CBN_SELCHANGE) ||
                id == IDC_OV_CHK_ONLY) {
                applyOverdueFilter(hDlg, st);
                return TRUE;
            }
            if (id == IDC_OV_BTN_REFRESH) {
                reloadOverdueData(hDlg, st);
                return TRUE;
            }
            if (id == IDC_OV_BTN_RETURN) {
                HWND hList = GetDlgItem(hDlg, IDC_OV_LIST);
                const int sel = hList ? ListView_GetNextItem(hList, -1, LVNI_SELECTED) : -1;
                if (sel < 0 || sel >= static_cast<int>(st->shown.size())) {
                    MessageBoxW(hDlg, L"Оберіть видачу в таблиці.", L"Контроль строків", MB_OK | MB_ICONINFORMATION);
                    return TRUE;
                }
                const db::RemoteLoan l = st->all[st->shown[static_cast<size_t>(sel)]];
                const auto out = st->gateway->returnItem(l.item_type, l.item_title, l.reader_name, st->actor);
                if (out.result == db::LoanOpResult::Ok) {
                    st->log->push_back({ L"Повернення (" + l.item_type + L"): " + l.item_title + L" <- " + l.reader_name,
                        l.days_overdue > 0 ? L"Повернено, прострочено " + std::to_wstring(l.days_overdue) + L" дн." : L"Повернено" });
                    st->modified = true;
                } else {
                    MessageBoxW(hDlg, describeLoanOpFailure(out, *st->gateway).c_str(), L"Повернення", MB_OK | MB_ICONWARNING);
                }
                reloadOverdueData(hDlg, st);
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}

inline bool showOverdueLoansDialog(
    HWND hParent,
    db::MySqlSyncGateway& gateway,
    const std::wstring& actor,
    bool can_return,
    const std::wstring& initial_query,
    bool only_overdue,
    std::vector<DialogAuditEntry>& out_log
) {
    OverdueDialogState st{};
    st.gateway = &gateway;
    st.actor = actor;
    st.can_return = can_return;
    st.initial_query = initial_query;
    st.initial_only_overdue = only_overdue;
    st.log = &out_log;
    runModalDialog(hParent, 425, 227, OverdueDlgProc, reinterpret_cast<LPARAM>(&st));
    return st.modified;
}

inline bool isLoanableSectionName(const std::wstring& tab_name) noexcept {
    return tab_name == L"Книги" || tab_name == L"CD/Відео/Аудіо";
}

inline int extractLeadingQuantity(const std::wstring& qty_field) noexcept {
    int val = _wtoi(qty_field.c_str());
    return val > 0 ? val : 0;
}

inline std::wstring formatUnitSuffix(const std::wstring& qty_field, const std::wstring& tab_name) {
    if (qty_field.find(L"прим") != std::wstring::npos) {
        return L" прим.";
    }
    if (qty_field.find(L"од") != std::wstring::npos) {
        return L" од.";
    }
    return (tab_name == L"Книги") ? L" прим." : L" од.";
}

inline std::wstring computeDueDateText(int days_count) {
    const int safe_days = (days_count > 0 && days_count <= 365) ? days_count : 14;
    SYSTEMTIME st{};
    GetLocalTime(&st);
    FILETIME ft{};
    SystemTimeToFileTime(&st, &ft);
    ULARGE_INTEGER uli{};
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    uli.QuadPart += static_cast<ULONGLONG>(safe_days) * 864000000000ULL;
    ft.dwLowDateTime = uli.LowPart;
    ft.dwHighDateTime = uli.HighPart;
    SYSTEMTIME due{};
    FileTimeToSystemTime(&ft, &due);
    wchar_t buf[32]{};
    swprintf_s(buf, L"%02u.%02u.%04u", due.wDay, due.wMonth, due.wYear);
    return buf;
}

inline bool applyLoanToRow(TabRowData& row, const std::wstring& tab_name, int days_count, std::wstring& out_due_date) {
    const int current_qty = extractLeadingQuantity(row.field4);
    if (current_qty <= 0) {
        return false;
    }
    const int next_qty = current_qty - 1;
    out_due_date = computeDueDateText(days_count);

    wchar_t qty_buf[64]{};
    swprintf_s(qty_buf, L"%d%s", next_qty, formatUnitSuffix(row.field4, tab_name).c_str());
    row.field4 = qty_buf;

    if (next_qty == 0) {
        row.field5 = L"Видано";
    } else if (row.field5.empty() || row.field5 == L"Доступно" || row.field5 == L"Медіатека" || row.field5 == L"Читальний зал") {
        row.field5 = L"Видано (до " + out_due_date + L")";
    }
    return true;
}


inline bool applyReturnToRow(TabRowData& row, const std::wstring& tab_name) {
    const int current_qty = extractLeadingQuantity(row.field4);
    const int next_qty = current_qty + 1;

    wchar_t qty_buf[64]{};
    swprintf_s(qty_buf, L"%d%s", next_qty, formatUnitSuffix(row.field4, tab_name).c_str());
    row.field4 = qty_buf;

    row.field5 = (tab_name == L"Книги") ? L"Доступно" : L"Медіатека";
    return true;
}

inline TabSectionContent* getMutableSectionByName(std::vector<TabSectionContent>& sections, const std::wstring& tab_name) noexcept;

inline void decrementReaderActiveLoans(std::vector<TabSectionContent>& sections, const std::wstring& preferred_reader = L"") {
    TabSectionContent* readers_sec = getMutableSectionByName(sections, L"Читачі");
    if (!readers_sec || readers_sec->rows.empty()) {
        return;
    }

    auto decRow = [](TabRowData& r_row) -> bool {
        const int prev_loans = extractLeadingQuantity(r_row.field4);
        if (prev_loans > 0) {
            wchar_t loans_buf[32]{};
            swprintf_s(loans_buf, L"%d кн.", prev_loans - 1);
            r_row.field4 = loans_buf;
            return true;
        }
        return false;
    };

    if (!preferred_reader.empty()) {
        for (auto& r_row : readers_sec->rows) {
            if (r_row.field1 == preferred_reader && decRow(r_row)) {
                return;
            }
        }
    }
    for (auto& r_row : readers_sec->rows) {
        if (decRow(r_row)) {
            return;
        }
    }
}

inline double calculateServiceFee(int kind_index, int quantity) noexcept {
    if (quantity <= 0) {
        return 0.0;
    }
    const double qty = static_cast<double>(quantity);
    if (kind_index == 1) {
        return qty * kLamPricePerSheetUah;
    }
    if (kind_index == 2) {
        return qty * kInternetPricePerMinUah;
    }
    return qty * kCopyPricePerPageUah;
}

// Перевірка облікового запису адміністратора. Читачі перевіряються через CredentialService.
inline bool authenticateCredentials(const std::wstring& login, const std::wstring& password, Role& out_role) noexcept {
    if (login == L"адмін" && password == L"12345678") {
        out_role = Role::Administrator;
        return true;
    }
    return false;
}

inline const wchar_t* roleToLabel(Role role) noexcept {
    switch (role) {
        case Role::Administrator: return L"Administrator";
        case Role::Librarian:     return L"Librarian";
        case Role::Client:
        default:                  return L"Client";
    }
}

inline const wchar_t* versionToLabel(ReleaseVersion ver) noexcept {
    switch (ver) {
        case ReleaseVersion::V1_0_0: return L"1.0.0";
        case ReleaseVersion::V2_0_0: return L"2.0.0";
        case ReleaseVersion::V2_0_1:
        default:                     return L"2.0.1";
    }
}

inline int versionToIndex(ReleaseVersion ver) noexcept {
    switch (ver) {
        case ReleaseVersion::V1_0_0: return 0;
        case ReleaseVersion::V2_0_0: return 1;
        case ReleaseVersion::V2_0_1:
        default:                     return 2;
    }
}

inline std::vector<std::wstring> buildLoginChoices(const std::vector<TabSectionContent>& sections) {
    std::vector<std::wstring> choices;
    choices.push_back(L"адмін");

    auto addUnique = [&choices](const std::wstring& name) {
        if (name.empty()) {
            return;
        }
        if (std::find(choices.begin(), choices.end(), name) == choices.end()) {
            choices.push_back(name);
        }
    };

    for (const auto& s : sections) {
        if (s.tab_name == L"Читачі") {
            for (const auto& r : s.rows) {
                addUnique(r.field1);
            }
        }
    }
    addUnique(L"користувач");
    return choices;
}

inline std::vector<TabSectionContent> buildTabSections() {
    std::vector<TabSectionContent> sections;

    {
        TabSectionContent sec;
        sec.tab_name = L"Книги";
        sec.col_id = L"ID";
        sec.col1 = L"Назва видання";
        sec.col2 = L"Автор";
        sec.col3 = L"Категорія / Шифр";
        sec.col4 = L"Примірників";
        sec.col5 = L"Статус";
        sec.lbl_f1 = L"Назва видання:";
        sec.lbl_f2 = L"Автор:";
        sec.lbl_f3 = L"Категорія / Шифр:";
        sec.lbl_f4 = L"Примірників:";
        sec.lbl_f5 = L"Статус:";
        sec.description = L"Розділ «Книги» (v1.0.0+): розділені поля назви, автора, категорії, кількості примірників і статусу.";
        sec.min_version_index = 0;
        sec.rows = {
            TabRowData{ 1, L"Конструювання програмного забезпечення", L"Швець О.М.", L"Підручник / КСЗ", L"12 прим.", L"Доступно" },
            TabRowData{ 2, L"Системи управління базами даних MySQL", L"Коваленко В.І.", L"Довідник / БД", L"7 прим.", L"Доступно" },
            TabRowData{ 3, L"Програмування на C++17 для Windows", L"Бондар Д.П.", L"Монографія / C++", L"4 прим.", L"Видано" }
        };
        sections.push_back(sec);
    }

    {
        TabSectionContent sec;
        sec.tab_name = L"Читачі";
        sec.col_id = L"ID";
        sec.col1 = L"ПІБ читача";
        sec.col2 = L"№ квитка";
        sec.col3 = L"Категорія читача";
        sec.col4 = L"Активних книг";
        sec.col5 = L"Заборгованість, грн";
        sec.lbl_f1 = L"ПІБ читача:";
        sec.lbl_f2 = L"№ квитка:";
        sec.lbl_f3 = L"Категорія читача:";
        sec.lbl_f4 = L"Активних книг:";
        sec.lbl_f5 = L"Заборгованість, грн:";
        sec.description = L"Розділ «Читачі» (v1.0.0+): список читачів також формує випадаючий список логінів при вході.";
        sec.min_version_index = 0;
        sec.rows = {
            TabRowData{ 11, L"Коваленко Олена Сергіївна", L"№1042", L"Студент", L"2 кн.", L"0.00" },
            TabRowData{ 12, L"Мельник Ігор Володимирович", L"№1089", L"Викладач", L"3 кн.", L"0.00" },
            TabRowData{ 13, L"Ткаченко Марія Петрівна", L"№1115", L"Читач", L"1 кн.", L"15.00" }
        };
        sections.push_back(sec);
    }

    {
        TabSectionContent sec;
        sec.tab_name = L"Постачальники";
        sec.col_id = L"ID";
        sec.col1 = L"Постачальник";
        sec.col2 = L"Напрям постачання";
        sec.col3 = L"Угода / Тип";
        sec.col4 = L"Партій";
        sec.col5 = L"Сума поставок, грн";
        sec.lbl_f1 = L"Постачальник:";
        sec.lbl_f2 = L"Напрям постачання:";
        sec.lbl_f3 = L"Угода / Тип:";
        sec.lbl_f4 = L"Партій:";
        sec.lbl_f5 = L"Сума поставок, грн:";
        sec.description = L"Розділ «Постачальники» (v1.0.0+): контрагент, напрям, реквізити угоди, кількість партій і сума поставок.";
        sec.min_version_index = 0;
        sec.rows = {
            TabRowData{ 21, L"ТОВ «АкадемКнига»", L"Навчальна та наукова література", L"Договір №14", L"6 партій", L"48 500.00" },
            TabRowData{ 22, L"ПВКФ «МедіаСервіс»", L"Електронні та аудіоносії", L"Договір №29", L"3 партії", L"14 200.00" }
        };
        sections.push_back(sec);
    }

    {
        TabSectionContent sec;
        sec.tab_name = L"CD/Відео/Аудіо";
        sec.col_id = L"ID";
        sec.col1 = L"Назва носія";
        sec.col2 = L"Формат носія";
        sec.col3 = L"Тип колекції";
        sec.col4 = L"Одиниць";
        sec.col5 = L"Розміщення / Статус";
        sec.lbl_f1 = L"Назва носія:";
        sec.lbl_f2 = L"Формат носія:";
        sec.lbl_f3 = L"Тип колекції:";
        sec.lbl_f4 = L"Одиниць:";
        sec.lbl_f5 = L"Розміщення / Статус:";
        sec.description = L"Розділ «CD/Відео/Аудіо» (v2.0.0+): облік DVD, Audio CD та відео/аудіоколекцій з окремими полями.";
        sec.min_version_index = 1;
        sec.rows = {
            TabRowData{ 31, L"Лекції з архітектури ПЗ", L"DVD", L"Навчальний курс", L"5 од.", L"Медіатека" },
            TabRowData{ 32, L"Збірка англійської фонетики", L"Audio CD", L"Мовний курс", L"8 од.", L"Читальний зал" }
        };
        sections.push_back(sec);
    }

    {
        TabSectionContent sec;
        sec.tab_name = L"Конференції";
        sec.col_id = L"ID";
        sec.col1 = L"Захід / Конференція";
        sec.col2 = L"Зал проведення";
        sec.col3 = L"Організатор";
        sec.col4 = L"Учасників";
        sec.col5 = L"Статус бронювання";
        sec.lbl_f1 = L"Захід / Конференція:";
        sec.lbl_f2 = L"Зал проведення:";
        sec.lbl_f3 = L"Організатор:";
        sec.lbl_f4 = L"Учасників:";
        sec.lbl_f5 = L"Статус бронювання:";
        sec.description = L"Розділ «Конференції» (v2.0.0+): захід, зал, організатор, кількість учасників і статус.";
        sec.min_version_index = 1;
        sec.rows = {
            TabRowData{ 41, L"Сучасні технології інженерії ПЗ", L"Конференц-зал №1", L"Кафедра ІПЗ", L"65 осіб", L"Підтверджено" },
            TabRowData{ 42, L"Семінар з відкритих баз даних", L"Актовий зал", L"Бібліотека", L"40 осіб", L"Заплановано" }
        };
        sections.push_back(sec);
    }

    {
        TabSectionContent sec;
        sec.tab_name = L"Платні послуги";
        sec.col_id = L"ID";
        sec.col1 = L"Послуга";
        sec.col2 = L"Тариф";
        sec.col3 = L"Одиниця виміру";
        sec.col4 = L"Обсяг";
        sec.col5 = L"Сума, грн";
        sec.lbl_f1 = L"Послуга:";
        sec.lbl_f2 = L"Тариф:";
        sec.lbl_f3 = L"Одиниця виміру:";
        sec.lbl_f4 = L"Обсяг:";
        sec.lbl_f5 = L"Сума, грн:";
        sec.description = L"Розділ «Платні послуги» (v2.0.0+): копіювання (2.50 грн/стор.), ламінування (15.00 грн/арк.), Інтернет (0.50 грн/хв).";
        sec.min_version_index = 1;
        sec.rows = {
            TabRowData{ 51, L"Копіювання документів", L"2.50 грн", L"стор.", L"10 стор.", L"25.00" },
            TabRowData{ 52, L"Ламінування формату A4", L"15.00 грн", L"арк.", L"2 арк.", L"30.00" },
            TabRowData{ 53, L"Інтернет-доступ", L"0.50 грн", L"хв", L"20 хв", L"10.00" }
        };
        sections.push_back(sec);
    }

    {
        TabSectionContent sec;
        sec.tab_name = L"Журнал аудиту";
        sec.col_id = L"ID";
        sec.col1 = L"Подія / Операція";
        sec.col2 = L"Користувач";
        sec.col3 = L"Роль";
        sec.col4 = L"Час";
        sec.col5 = L"Результат";
        sec.lbl_f1 = L"Подія / Операція:";
        sec.lbl_f2 = L"Користувач:";
        sec.lbl_f3 = L"Роль:";
        sec.lbl_f4 = L"Час:";
        sec.lbl_f5 = L"Результат:";
        sec.description = L"Розділ «Журнал аудиту» (v2.0.1+): подія, користувач, роль, дата й час, результат. Записи спільні для всіх екземплярів програми. Прострочені видачі — кнопка «Прострочені» (Ctrl+O).";
        sec.min_version_index = 2;
        sec.rows = {
            TabRowData{ 71, L"Вхід у систему", L"адмін", L"Administrator", L"09:00:12", L"Успішно" },
            TabRowData{ 72, L"Оформлення послуги копіювання", L"адмін", L"Administrator", L"09:14:40", L"Записано" },
            TabRowData{ 73, L"Перегляд каталогу", L"Коваленко Олена Сергіївна", L"Client", L"09:20:05", L"OK" }
        };
        sections.push_back(sec);
    }

    return sections;
}

inline int countVisibleSections(const std::vector<TabSectionContent>& sections, ReleaseVersion ver) noexcept {
    const int v_idx = versionToIndex(ver);
    int cnt = 0;
    for (const auto& s : sections) {
        if (s.min_version_index <= v_idx) {
            ++cnt;
        }
    }
    return cnt > 0 ? cnt : 1;
}

inline const TabSectionContent* getVisibleSectionAt(const std::vector<TabSectionContent>& sections, ReleaseVersion ver, int vis_idx) noexcept {
    const int v_idx = versionToIndex(ver);
    int cur = 0;
    for (const auto& s : sections) {
        if (s.min_version_index <= v_idx) {
            if (cur == vis_idx) {
                return &s;
            }
            ++cur;
        }
    }
    return sections.empty() ? nullptr : &sections.front();
}

inline TabSectionContent* getMutableSectionByName(std::vector<TabSectionContent>& sections, const std::wstring& tab_name) noexcept {
    for (auto& s : sections) {
        if (s.tab_name == tab_name) {
            return &s;
        }
    }
    return sections.empty() ? nullptr : &sections.front();
}

inline void applyRemoteRecordsToSections(std::vector<TabSectionContent>& sections, const std::vector<db::RemoteRowRecord>& remote_rows) {
    for (auto& sec : sections) {
        sec.rows.clear();
    }
    for (const auto& rr : remote_rows) {
        TabSectionContent* target = getMutableSectionByName(sections, rr.section_name);
        if (target) {
            target->rows.push_back(TabRowData{
                rr.id,
                rr.field1,
                rr.field2,
                rr.field3,
                rr.field4,
                rr.field5
            });
        }
    }
}

inline void applyRemoteReadersToSections(std::vector<TabSectionContent>& sections, const std::vector<db::RemoteReaderEntry>& remote_readers) {
    if (remote_readers.empty()) {
        return;
    }
    TabSectionContent* readers_sec = getMutableSectionByName(sections, L"Читачі");
    if (!readers_sec) {
        return;
    }
    readers_sec->rows.clear();
    int idx = 11;
    for (const auto& rd : remote_readers) {
        readers_sec->rows.push_back(TabRowData{
            rd.id > 0 ? rd.id : idx++,
            rd.full_name,
            rd.ticket_no.empty() ? L"№—" : rd.ticket_no,
            rd.reader_category.empty() ? L"Читач" : rd.reader_category,
            std::to_wstring(rd.active_loans) + L" кн.",
            rd.debt_uah.empty() ? L"0.00" : rd.debt_uah
        });
    }
}

namespace detail {

enum InputDlgId {
    IDC_INP_KIND     = 3101,
    IDC_INP_F1       = 3102,
    IDC_INP_F2       = 3103,
    IDC_INP_F3       = 3104,
    IDC_INP_F4       = 3105,
    IDC_INP_F5       = 3106,
    IDC_INP_SUM_LBL  = 3107,
    IDC_INP_PASS     = 3108,
    IDC_INP_OK       = IDOK,
    IDC_INP_CANCEL   = IDCANCEL,

    IDC_AUTH_LOGIN   = 3201,
    IDC_AUTH_PASS    = 3202,
    IDC_AUTH_HINT    = 3203,

    IDC_CFG_HOST     = 3301,
    IDC_CFG_PORT     = 3302,
    IDC_CFG_DB       = 3303,
    IDC_CFG_USER     = 3304,
    IDC_CFG_PASS     = 3305,
    IDC_CFG_INTERVAL = 3306,

    IDC_LOAN_READER  = 3401,
    IDC_LOAN_DAYS    = 3402,
    IDC_LOAN_DUE_LBL = 3403,

    IDC_PW_OLD       = 3801,
    IDC_PW_NEW       = 3802,
    IDC_PW_CONFIRM   = 3803
};

struct InputDlgState {
    bool ask_password{false};
    std::wstring title_caption;
    std::wstring tab_name;
    std::wstring lbl_f1;
    std::wstring lbl_f2;
    std::wstring lbl_f3;
    std::wstring lbl_f4;
    std::wstring lbl_f5;
    TabRowData seed_row{};
    bool is_service{false};
    bool is_edit{false};
    RecordDialogPayload* out{nullptr};
};

struct AuthDlgState {
    std::vector<std::wstring> login_choices;
    std::wstring initial_login;
    AuthResult* out{nullptr};
    CredentialService* creds{nullptr};
};

struct MySqlCfgDlgState {
    db::MySqlConfig cfg;
    bool saved{false};
};

inline std::wstring getEditTextW(HWND hDlg, int ctrl_id) {
    return getControlTextW(hDlg, ctrl_id);
}

inline void recalcServiceDialogSum(HWND hDlg) {
    HWND hCombo = GetDlgItem(hDlg, IDC_INP_KIND);
    int kind_idx = hCombo ? static_cast<int>(SendMessageW(hCombo, CB_GETCURSEL, 0, 0)) : 0;
    if (kind_idx < 0) {
        kind_idx = 0;
    }

    std::wstring qty_txt = getEditTextW(hDlg, IDC_INP_F4);
    int qty = _wtoi(qty_txt.c_str());
    if (qty < 0) {
        qty = 0;
    }

    const double fee = calculateServiceFee(kind_idx, qty);
    wchar_t fee_buf[64]{};
    swprintf_s(fee_buf, L"%.2f", fee);
    SetDlgItemTextW(hDlg, IDC_INP_F5, fee_buf);

    wchar_t lbl_buf[128]{};
    swprintf_s(lbl_buf, L"До сплати: %.2f грн", fee);
    SetDlgItemTextW(hDlg, IDC_INP_SUM_LBL, lbl_buf);
}

inline void applyServiceKindPreset(HWND hDlg) {
    HWND hCombo = GetDlgItem(hDlg, IDC_INP_KIND);
    int kind_idx = hCombo ? static_cast<int>(SendMessageW(hCombo, CB_GETCURSEL, 0, 0)) : 0;
    if (kind_idx < 0) {
        kind_idx = 0;
    }

    const wchar_t* names[] = {
        L"Копіювання документів",
        L"Ламінування формату A4",
        L"Інтернет-доступ"
    };
    const wchar_t* tariffs[] = {
        L"2.50 грн",
        L"15.00 грн",
        L"0.50 грн"
    };
    const wchar_t* units[] = {
        L"стор.",
        L"арк.",
        L"хв"
    };

    SetDlgItemTextW(hDlg, IDC_INP_F1, names[kind_idx]);
    SetDlgItemTextW(hDlg, IDC_INP_F2, tariffs[kind_idx]);
    SetDlgItemTextW(hDlg, IDC_INP_F3, units[kind_idx]);
    recalcServiceDialogSum(hDlg);
}

inline INT_PTR CALLBACK RecordInputDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<InputDlgState*>(GetWindowLongPtrW(hDlg, GWLP_USERDATA));

    switch (msg) {
        case WM_INITDIALOG: {
            st = reinterpret_cast<InputDlgState*>(lParam);
            SetWindowLongPtrW(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            SetWindowTextW(hDlg, st->title_caption.c_str());

            HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hDlg, GWLP_HINSTANCE));
            int y = 12;

            if (st->is_service) {
                CreateWindowExW(0, L"STATIC", L"Вид послуги:", WS_CHILD | WS_VISIBLE,
                    14, y + 3, 140, 20, hDlg, nullptr, hInst, nullptr);
                HWND hCombo = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP,
                    160, y, 285, 140, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_INP_KIND)), hInst, nullptr);
                SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Копіювання (2.50 грн/стор.)"));
                SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Ламінування (15.00 грн/арк.)"));
                SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Інтернет-доступ (0.50 грн/хв)"));
                SendMessageW(hCombo, CB_SETCURSEL, 0, 0);
                y += 32;
            }

            const wchar_t* labels[5] = {
                st->lbl_f1.c_str(), st->lbl_f2.c_str(), st->lbl_f3.c_str(), st->lbl_f4.c_str(), st->lbl_f5.c_str()
            };
            const int ids[5] = { IDC_INP_F1, IDC_INP_F2, IDC_INP_F3, IDC_INP_F4, IDC_INP_F5 };
            std::wstring defaults[5];
            if (st->is_edit && !st->seed_row.field1.empty()) {
                defaults[0] = st->seed_row.field1;
                defaults[1] = st->seed_row.field2;
                defaults[2] = st->seed_row.field3;
                defaults[3] = st->seed_row.field4;
                defaults[4] = st->seed_row.field5;
            } else if (st->is_service) {
                defaults[0] = L"Копіювання документів";
                defaults[1] = L"2.50 грн";
                defaults[2] = L"стор.";
                defaults[3] = L"1";
                defaults[4] = L"2.50";
            } else {
                defaults[0] = L"";
                defaults[1] = L"";
                defaults[2] = st->tab_name;
                defaults[3] = L"1 од.";
                defaults[4] = L"Активно";
            }

            for (int i = 0; i < 5; ++i) {
                CreateWindowExW(0, L"STATIC", labels[i], WS_CHILD | WS_VISIBLE,
                    14, y + 3, 140, 20, hDlg, nullptr, hInst, nullptr);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", defaults[i].c_str(),
                    WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
                    160, y, 285, 24, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ids[i])), hInst, nullptr);
                y += 32;
            }

            if (st->ask_password) {
                CreateWindowExW(0, L"STATIC", L"Пароль читача:", WS_CHILD | WS_VISIBLE,
                    14, y + 3, 140, 20, hDlg, nullptr, hInst, nullptr);
                HWND hPass = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                    WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_PASSWORD | WS_TABSTOP,
                    160, y, 285, 24, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_INP_PASS)), hInst, nullptr);
                SendMessageW(hPass, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"порожньо — початковий пароль 1234"));
                y += 32;
            }

            if (st->is_service) {
                CreateWindowExW(0, L"STATIC", L"До сплати: 2.50 грн",
                    WS_CHILD | WS_VISIBLE, 14, y + 4, 210, 20,
                    hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_INP_SUM_LBL)), hInst, nullptr);
            }

            CreateWindowExW(0, L"BUTTON", L"Зберегти",
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP,
                245, y, 95, 28, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_INP_OK)), hInst, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Скасувати",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                350, y, 95, 28, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_INP_CANCEL)), hInst, nullptr);

            if (st->is_service) {
                recalcServiceDialogSum(hDlg);
            }
            SetFocus(GetDlgItem(hDlg, IDC_INP_F1));
            return FALSE;
        }
        case WM_COMMAND: {
            if (!st || !st->out) {
                break;
            }
            const int id = LOWORD(wParam);
            const int code = HIWORD(wParam);

            if (st->is_service && id == IDC_INP_KIND && code == CBN_SELCHANGE) {
                applyServiceKindPreset(hDlg);
                return TRUE;
            }
            if (st->is_service && id == IDC_INP_F4 && code == EN_CHANGE) {
                recalcServiceDialogSum(hDlg);
                return TRUE;
            }
            if (id == IDC_INP_OK) {
                std::wstring f1 = getEditTextW(hDlg, IDC_INP_F1);
                if (f1.empty()) {
                    MessageBoxW(hDlg, L"Заповніть перше обов'язкове поле.", L"Перевірка вводу", MB_OK | MB_ICONWARNING);
                    SetFocus(GetDlgItem(hDlg, IDC_INP_F1));
                    return TRUE;
                }

                std::wstring f4 = getEditTextW(hDlg, IDC_INP_F4);
                if (st->is_service) {
                    HWND hCombo = GetDlgItem(hDlg, IDC_INP_KIND);
                    int kind_idx = hCombo ? static_cast<int>(SendMessageW(hCombo, CB_GETCURSEL, 0, 0)) : 0;
                    const wchar_t* units[] = { L"стор.", L"арк.", L"хв" };
                    int q_num = _wtoi(f4.c_str());
                    if (q_num > 0 && f4.find(L' ') == std::wstring::npos) {
                        wchar_t q_with_unit[64]{};
                        swprintf_s(q_with_unit, L"%d %s", q_num, units[(kind_idx >= 0 && kind_idx < 3) ? kind_idx : 0]);
                        f4 = q_with_unit;
                    }
                }

                std::wstring new_password;
                if (st->ask_password) {
                    new_password = getEditTextW(hDlg, IDC_INP_PASS);
                    if (new_password.empty()) {
                        new_password = auth::kDefaultReaderPassword;
                    } else {
                        std::wstring pw_err;
                        if (!auth::validatePassword(new_password, pw_err)) {
                            MessageBoxW(hDlg, pw_err.c_str(), L"Пароль читача", MB_OK | MB_ICONWARNING);
                            SetFocus(GetDlgItem(hDlg, IDC_INP_PASS));
                            return TRUE;
                        }
                    }
                }

                st->out->saved = true;
                st->out->password = new_password;
                st->out->field1 = f1;
                st->out->field2 = getEditTextW(hDlg, IDC_INP_F2);
                st->out->field3 = getEditTextW(hDlg, IDC_INP_F3);
                st->out->field4 = f4;
                st->out->field5 = getEditTextW(hDlg, IDC_INP_F5);
                EndDialog(hDlg, IDOK);
                return TRUE;
            }
            if (id == IDC_INP_CANCEL) {
                st->out->saved = false;
                EndDialog(hDlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}

inline INT_PTR CALLBACK AuthInputDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<AuthDlgState*>(GetWindowLongPtrW(hDlg, GWLP_USERDATA));

    switch (msg) {
        case WM_INITDIALOG: {
            st = reinterpret_cast<AuthDlgState*>(lParam);
            SetWindowLongPtrW(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            SetWindowTextW(hDlg, L"Вхід / Зміна користувача — ІС «БібліоСервіс»");

            HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hDlg, GWLP_HINSTANCE));
            CreateWindowExW(0, L"STATIC", L"Логін:", WS_CHILD | WS_VISIBLE,
                14, 18, 95, 20, hDlg, nullptr, hInst, nullptr);

            HWND hComboLogin = CreateWindowExW(
                0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                115, 14, 265, 200, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_AUTH_LOGIN)), hInst, nullptr
            );

            int sel_idx = 0;
            for (size_t i = 0; i < st->login_choices.size(); ++i) {
                const int added = static_cast<int>(SendMessageW(
                    hComboLogin, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(st->login_choices[i].c_str())
                ));
                if (!st->initial_login.empty() && st->login_choices[i] == st->initial_login && added >= 0) {
                    sel_idx = added;
                }
            }
            if (hComboLogin && !st->login_choices.empty()) {
                SendMessageW(hComboLogin, CB_SETCURSEL, static_cast<WPARAM>(sel_idx), 0);
            }

            CreateWindowExW(0, L"STATIC", L"Пароль:", WS_CHILD | WS_VISIBLE,
                14, 52, 95, 20, hDlg, nullptr, hInst, nullptr);
            CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_PASSWORD | WS_TABSTOP,
                115, 48, 265, 24, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_AUTH_PASS)), hInst, nullptr);

            CreateWindowExW(0, L"STATIC",
                L"«адмін» — пароль 12345678; читачі — особистий пароль (початковий 1234)",
                WS_CHILD | WS_VISIBLE,
                14, 82, 366, 30, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_AUTH_HINT)), hInst, nullptr);

            CreateWindowExW(0, L"BUTTON", L"Увійти",
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP,
                182, 120, 92, 28, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_INP_OK)), hInst, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Скасувати",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                288, 120, 92, 28, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_INP_CANCEL)), hInst, nullptr);

            SetFocus(hComboLogin);
            return FALSE;
        }
        case WM_COMMAND: {
            if (!st || !st->out) {
                break;
            }
            const int id = LOWORD(wParam);
            if (id == IDC_INP_OK) {
                const std::wstring login = getEditTextW(hDlg, IDC_AUTH_LOGIN);
                const std::wstring pass  = getEditTextW(hDlg, IDC_AUTH_PASS);
                Role resolved_role = Role::Client;
                bool ok = false;
                std::wstring fail_msg;
                if (login == L"адмін") {
                    ok = authenticateCredentials(login, pass, resolved_role);
                    if (!ok) {
                        fail_msg = L"Невірний пароль адміністратора.";
                    }
                } else if (!login.empty()) {
                    if (st->creds) {
                        switch (st->creds->verifyReader(login, pass)) {
                            case CredentialService::VerifyResult::Ok:
                                ok = true;
                                resolved_role = Role::Client;
                                break;
                            case CredentialService::VerifyResult::NoConnection:
                                fail_msg = L"Немає зв'язку з MySQL, тому пароль читача перевірити неможливо.\n\n" +
                                    st->creds->lastError() +
                                    L"\n\nУвійдіть як «адмін» і перевірте Файл → Налаштування MySQL.";
                                break;
                            default:
                                fail_msg = L"Невірний пароль.\nПочатковий пароль читача — 1234; змінити його можна після входу (Файл → Змінити пароль).";
                                break;
                        }
                    } else {
                        ok = (pass == auth::kDefaultReaderPassword);
                        if (!ok) {
                            fail_msg = L"Невірний пароль.";
                        }
                    }
                } else {
                    fail_msg = L"Оберіть користувача.";
                }

                if (ok) {
                    st->out->authenticated = true;
                    st->out->username = login;
                    st->out->role = resolved_role;
                    EndDialog(hDlg, IDOK);
                } else {
                    MessageBoxW(hDlg, fail_msg.c_str(), L"Помилка входу", MB_OK | MB_ICONERROR);
                    SetFocus(GetDlgItem(hDlg, IDC_AUTH_PASS));
                }
                return TRUE;
            }
            if (id == IDC_INP_CANCEL) {
                st->out->authenticated = false;
                EndDialog(hDlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}

struct PasswordDlgState {
    std::wstring caption;
    std::wstring info;
    bool ask_old{false};
    std::wstring default_new;
    std::wstring old_pw;
    std::wstring new_pw;
    bool accepted{false};
};

inline INT_PTR CALLBACK PasswordDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<PasswordDlgState*>(GetWindowLongPtrW(hDlg, GWLP_USERDATA));
    switch (msg) {
        case WM_INITDIALOG: {
            st = reinterpret_cast<PasswordDlgState*>(lParam);
            SetWindowLongPtrW(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            SetWindowTextW(hDlg, st->caption.c_str());
            HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hDlg, GWLP_HINSTANCE));

            CreateWindowExW(0, L"STATIC", st->info.c_str(), WS_CHILD | WS_VISIBLE,
                14, 10, 370, 36, hDlg, nullptr, hInst, nullptr);
            int y = 50;
            auto row = [&](const wchar_t* label, int ctrl_id, const std::wstring& text) {
                CreateWindowExW(0, L"STATIC", label, WS_CHILD | WS_VISIBLE, 14, y + 3, 135, 20, hDlg, nullptr, hInst, nullptr);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", text.c_str(),
                    WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_PASSWORD | WS_TABSTOP,
                    155, y, 230, 24, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ctrl_id)), hInst, nullptr);
                y += 32;
            };
            if (st->ask_old) {
                row(L"Поточний пароль:", IDC_PW_OLD, L"");
            }
            row(L"Новий пароль:", IDC_PW_NEW, st->default_new);
            row(L"Підтвердження:", IDC_PW_CONFIRM, st->default_new);

            CreateWindowExW(0, L"BUTTON", L"Зберегти", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP,
                185, y + 6, 95, 28, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDOK)), hInst, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Скасувати", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                290, y + 6, 95, 28, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDCANCEL)), hInst, nullptr);

            applyUiFont(hDlg);
            SetFocus(GetDlgItem(hDlg, st->ask_old ? IDC_PW_OLD : IDC_PW_NEW));
            return FALSE;
        }
        case WM_COMMAND: {
            if (!st) {
                break;
            }
            const int id = LOWORD(wParam);
            if (id == IDOK) {
                const std::wstring old_pw = st->ask_old ? getControlTextW(hDlg, IDC_PW_OLD) : L"";
                const std::wstring new_pw = getControlTextW(hDlg, IDC_PW_NEW);
                const std::wstring confirm = getControlTextW(hDlg, IDC_PW_CONFIRM);
                if (st->ask_old && old_pw.empty()) {
                    MessageBoxW(hDlg, L"Введіть поточний пароль.", L"Пароль", MB_OK | MB_ICONWARNING);
                    SetFocus(GetDlgItem(hDlg, IDC_PW_OLD));
                    return TRUE;
                }
                std::wstring err;
                if (!auth::validatePassword(new_pw, err)) {
                    MessageBoxW(hDlg, err.c_str(), L"Пароль", MB_OK | MB_ICONWARNING);
                    SetFocus(GetDlgItem(hDlg, IDC_PW_NEW));
                    return TRUE;
                }
                if (new_pw != confirm) {
                    MessageBoxW(hDlg, L"Новий пароль і підтвердження не збігаються.", L"Пароль", MB_OK | MB_ICONWARNING);
                    SetFocus(GetDlgItem(hDlg, IDC_PW_CONFIRM));
                    return TRUE;
                }
                st->old_pw = old_pw;
                st->new_pw = new_pw;
                st->accepted = true;
                EndDialog(hDlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                EndDialog(hDlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}

inline INT_PTR CALLBACK MySqlCfgDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<MySqlCfgDlgState*>(GetWindowLongPtrW(hDlg, GWLP_USERDATA));
    switch (msg) {
        case WM_INITDIALOG: {
            st = reinterpret_cast<MySqlCfgDlgState*>(lParam);
            SetWindowLongPtrW(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            SetWindowTextW(hDlg, L"Налаштування MySQL (багатопристроєвий обмін)");

            HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hDlg, GWLP_HINSTANCE));
            struct FieldSpec { const wchar_t* lbl; int id; std::wstring val; };
            std::wstring interval_str = std::to_wstring(st->cfg.sync_interval_sec);
            FieldSpec fields[] = {
                { L"Хост (IP/DNS):", IDC_CFG_HOST, st->cfg.host },
                { L"Порт:", IDC_CFG_PORT, st->cfg.port },
                { L"База даних:", IDC_CFG_DB, st->cfg.database },
                { L"Користувач MySQL:", IDC_CFG_USER, st->cfg.db_user },
                { L"Пароль MySQL:", IDC_CFG_PASS, st->cfg.db_password },
                { L"Інтервал синхр. (сек):", IDC_CFG_INTERVAL, interval_str }
            };

            int y = 14;
            for (const auto& f : fields) {
                CreateWindowExW(0, L"STATIC", f.lbl, WS_CHILD | WS_VISIBLE,
                    14, y + 3, 150, 20, hDlg, nullptr, hInst, nullptr);
                DWORD style = WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP;
                if (f.id == IDC_CFG_PASS) {
                    style |= ES_PASSWORD;
                }
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", f.val.c_str(),
                    style, 170, y, 220, 24, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(f.id)), hInst, nullptr);
                y += 30;
            }

            CreateWindowExW(0, L"BUTTON", L"Зберегти",
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP,
                195, y + 4, 92, 28, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_INP_OK)), hInst, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Скасувати",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                298, y + 4, 92, 28, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_INP_CANCEL)), hInst, nullptr);
            return FALSE;
        }
        case WM_COMMAND: {
            if (!st) break;
            if (LOWORD(wParam) == IDC_INP_OK) {
                st->cfg.host = getEditTextW(hDlg, IDC_CFG_HOST);
                st->cfg.port = getEditTextW(hDlg, IDC_CFG_PORT);
                st->cfg.database = getEditTextW(hDlg, IDC_CFG_DB);
                st->cfg.db_user = getEditTextW(hDlg, IDC_CFG_USER);
                st->cfg.db_password = getEditTextW(hDlg, IDC_CFG_PASS);
                int sec = _wtoi(getEditTextW(hDlg, IDC_CFG_INTERVAL).c_str());
                st->cfg.sync_interval_sec = (sec >= 1 && sec <= 3600) ? sec : 5;
                st->saved = true;
                EndDialog(hDlg, IDOK);
                return TRUE;
            }
            if (LOWORD(wParam) == IDC_INP_CANCEL) {
                st->saved = false;
                EndDialog(hDlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}



struct LoanDlgState {
    std::wstring item_title;
    std::wstring item_info;
    std::vector<std::wstring> readers;
    std::wstring default_reader;
    LoanDialogPayload* out{nullptr};
};

inline void refreshLoanDueLabel(HWND hDlg) {
    int days = _wtoi(getEditTextW(hDlg, IDC_LOAN_DAYS).c_str());
    if (days <= 0) {
        days = 14;
    }
    const std::wstring due = computeDueDateText(days);
    wchar_t buf[96]{};
    swprintf_s(buf, L"Термін повернення: %s", due.c_str());
    SetDlgItemTextW(hDlg, IDC_LOAN_DUE_LBL, buf);
}

inline INT_PTR CALLBACK LoanInputDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<LoanDlgState*>(GetWindowLongPtrW(hDlg, GWLP_USERDATA));
    switch (msg) {
        case WM_INITDIALOG: {
            st = reinterpret_cast<LoanDlgState*>(lParam);
            SetWindowLongPtrW(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            SetWindowTextW(hDlg, L"Видача видання / носія читачу");

            HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hDlg, GWLP_HINSTANCE));
            CreateWindowExW(0, L"STATIC", L"Примірник:", WS_CHILD | WS_VISIBLE,
                14, 14, 110, 20, hDlg, nullptr, hInst, nullptr);
            CreateWindowExW(0, L"STATIC", st->item_title.c_str(), WS_CHILD | WS_VISIBLE,
                130, 14, 275, 20, hDlg, nullptr, hInst, nullptr);

            CreateWindowExW(0, L"STATIC", L"Читач:", WS_CHILD | WS_VISIBLE,
                14, 44, 110, 20, hDlg, nullptr, hInst, nullptr);
            HWND hCombo = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                130, 40, 275, 180, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LOAN_READER)), hInst, nullptr);
            int sel = 0;
            for (size_t i = 0; i < st->readers.size(); ++i) {
                const int idx = static_cast<int>(SendMessageW(
                    hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(st->readers[i].c_str())
                ));
                if (!st->default_reader.empty() && st->readers[i] == st->default_reader && idx >= 0) {
                    sel = idx;
                }
            }
            if (hCombo && !st->readers.empty()) {
                SendMessageW(hCombo, CB_SETCURSEL, static_cast<WPARAM>(sel), 0);
            }

            CreateWindowExW(0, L"STATIC", L"Днів видачі:", WS_CHILD | WS_VISIBLE,
                14, 76, 110, 20, hDlg, nullptr, hInst, nullptr);
            CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"14",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
                130, 72, 90, 24, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LOAN_DAYS)), hInst, nullptr);

            CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                14, 106, 260, 20, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LOAN_DUE_LBL)), hInst, nullptr);
            refreshLoanDueLabel(hDlg);

            CreateWindowExW(0, L"BUTTON", L"Видати",
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP,
                210, 134, 92, 28, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_INP_OK)), hInst, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Скасувати",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                312, 134, 92, 28, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_INP_CANCEL)), hInst, nullptr);
            return FALSE;
        }
        case WM_COMMAND: {
            if (!st || !st->out) break;
            const int id = LOWORD(wParam);
            const int code = HIWORD(wParam);
            if (id == IDC_LOAN_DAYS && code == EN_CHANGE) {
                refreshLoanDueLabel(hDlg);
                return TRUE;
            }
            if (id == IDC_INP_OK) {
                std::wstring reader = getEditTextW(hDlg, IDC_LOAN_READER);
                if (reader.empty()) {
                    MessageBoxW(hDlg, L"Оберіть читача зі списку.", L"Перевірка вибору", MB_OK | MB_ICONWARNING);
                    return TRUE;
                }
                int days = _wtoi(getEditTextW(hDlg, IDC_LOAN_DAYS).c_str());
                if (days <= 0) {
                    days = 14;
                }
                st->out->confirmed = true;
                st->out->reader_name = reader;
                st->out->days_count = days;
                st->out->due_date = computeDueDateText(days);
                EndDialog(hDlg, IDOK);
                return TRUE;
            }
            if (id == IDC_INP_CANCEL) {
                st->out->confirmed = false;
                EndDialog(hDlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}

} // namespace detail

inline bool showLoanDialog(
    HWND hParent,
    const TabRowData& item_row,
    const std::vector<std::wstring>& readers,
    const std::wstring& default_reader,
    LoanDialogPayload& out_payload
) {
    out_payload.confirmed = false;
    detail::LoanDlgState state{};
    state.item_title = item_row.field1;
    state.item_info = item_row.field2;
    state.readers = readers;
    state.default_reader = default_reader;
    state.out = &out_payload;

    alignas(4) unsigned char tmpl_buf[sizeof(DLGTEMPLATE) + 16]{};
    auto* dt = reinterpret_cast<DLGTEMPLATE*>(tmpl_buf);
    dt->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    dt->cdit = 0;
    dt->x = 0;
    dt->y = 0;
    dt->cx = 280;
    dt->cy = 115;

    const INT_PTR res = DialogBoxIndirectParamW(
        GetModuleHandleW(nullptr),
        dt,
        hParent,
        detail::LoanInputDlgProc,
        reinterpret_cast<LPARAM>(&state)
    );
    return (res == IDOK && out_payload.confirmed);
}

inline bool showLoginDialog(
    HWND hParent,
    AuthResult& out_auth,
    const std::vector<std::wstring>& login_choices = { L"адмін", L"Коваленко Олена Сергіївна", L"Мельник Ігор Володимирович", L"Ткаченко Марія Петрівна" },
    const std::wstring& default_login = L"",
    CredentialService* creds = nullptr
) {
    out_auth.authenticated = false;

    detail::AuthDlgState state{};
    state.creds = creds;
    state.login_choices = login_choices;
    state.initial_login = default_login;
    state.out = &out_auth;

    alignas(4) unsigned char tmpl_buf[sizeof(DLGTEMPLATE) + 16]{};
    auto* dt = reinterpret_cast<DLGTEMPLATE*>(tmpl_buf);
    dt->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    dt->cdit = 0;
    dt->x = 0;
    dt->y = 0;
    dt->cx = 260;
    dt->cy = 104;

    const INT_PTR res = DialogBoxIndirectParamW(
        GetModuleHandleW(nullptr),
        dt,
        hParent,
        detail::AuthInputDlgProc,
        reinterpret_cast<LPARAM>(&state)
    );
    return (res == IDOK && out_auth.authenticated);
}

// Діалог пароля: зміна (ask_old = true) або встановлення нового (скидання адміністратором).
inline bool showPasswordDialog(
    HWND hParent,
    const std::wstring& caption,
    const std::wstring& info,
    bool ask_old,
    const std::wstring& default_new,
    std::wstring& out_old,
    std::wstring& out_new
) {
    detail::PasswordDlgState state{};
    state.caption = caption;
    state.info = info;
    state.ask_old = ask_old;
    state.default_new = default_new;

    alignas(4) unsigned char tmpl_buf[sizeof(DLGTEMPLATE) + 16]{};
    auto* dt = reinterpret_cast<DLGTEMPLATE*>(tmpl_buf);
    dt->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    dt->cdit = 0;
    dt->cx = 266;
    dt->cy = ask_old ? 118 : 102;

    DialogBoxIndirectParamW(GetModuleHandleW(nullptr), dt, hParent, detail::PasswordDlgProc, reinterpret_cast<LPARAM>(&state));
    if (!state.accepted) {
        return false;
    }
    out_old = state.old_pw;
    out_new = state.new_pw;
    return true;
}

inline bool showMySqlConfigDialog(HWND hParent, db::MySqlConfig& io_cfg) {
    detail::MySqlCfgDlgState state{};
    state.cfg = io_cfg;
    state.saved = false;

    alignas(4) unsigned char tmpl_buf[sizeof(DLGTEMPLATE) + 16]{};
    auto* dt = reinterpret_cast<DLGTEMPLATE*>(tmpl_buf);
    dt->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    dt->cdit = 0;
    dt->x = 0;
    dt->y = 0;
    dt->cx = 270;
    dt->cy = 148;

    const INT_PTR res = DialogBoxIndirectParamW(
        GetModuleHandleW(nullptr),
        dt,
        hParent,
        detail::MySqlCfgDlgProc,
        reinterpret_cast<LPARAM>(&state)
    );
    if (res == IDOK && state.saved) {
        io_cfg = state.cfg;
        return true;
    }
    return false;
}

// ---------- Шрифт інтерфейсу ----------
inline HFONT uiFont() {
    static HFONT font = []() -> HFONT {
        NONCLIENTMETRICSW ncm{};
        ncm.cbSize = sizeof(ncm);
        if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0)) {
            return CreateFontIndirectW(&ncm.lfMessageFont);
        }
        return static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    }();
    return font;
}

inline BOOL CALLBACK setUiFontEnumProc(HWND h, LPARAM) {
    SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont()), TRUE);
    return TRUE;
}

inline void applyUiFont(HWND parent) {
    SendMessageW(parent, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont()), FALSE);
    EnumChildWindows(parent, setUiFontEnumProc, 0);
}

#define BS_WIDEN2(x) L##x
#define BS_WIDEN(x) BS_WIDEN2(x)

inline void showAboutForm(HWND hParent, ReleaseVersion ver = ReleaseVersion::V2_0_1) {
    std::wstring msg = APP_NAME_STR;
    msg += L"\nІнформаційна система обліку та сервісів бібліотеки\n\n";
    msg += L"Версія застосунку: ";
    msg += APP_VERSION_STR;
    msg += L", ревізія ";
    msg += APP_REVISION_STR;
    msg += L"\nАктивний набір розділів: v";
    msg += versionToLabel(ver);
    msg += L"\nСКБД: ";
    msg += APP_DBMS_STR;
    msg += L"\nЗбірка: ";
    msg += BS_WIDEN(__DATE__);
    msg += L"\nАвтори: ";
    msg += APP_AUTHORS_STR;
    msg += L"\nТехнічна підтримка: ";
    msg += APP_SUPPORT_STR;
    msg += L"\n\nІсторія версій:\n"
           L"  • 1.0.0 — Книги, Читачі, Постачальники\n"
           L"  • 2.0.0 — CD/Відео/Аудіо, Конференції, Платні послуги\n"
           L"  • 2.0.1 — Журнал аудиту\n\n"
           L"Довідка — меню «Довідка» або клавіша F1.";
    MessageBoxW(hParent, msg.c_str(), L"Про програму", MB_OK | MB_ICONINFORMATION);
}

// ---------- Довідка ----------
struct HelpTopic {
    std::wstring title;
    std::wstring body;
};

inline std::wstring helpCrlf(const std::wstring& in) {
    std::wstring out;
    out.reserve(in.size() + 64);
    for (wchar_t ch : in) {
        if (ch == L'\n') {
            out += L"\r\n";
        } else {
            out += ch;
        }
    }
    return out;
}

inline std::vector<HelpTopic> buildHelpTopics() {
    wchar_t tariffs[320]{};
    swprintf_s(
        tariffs,
        L"  • Копіювання — %.2f грн за сторінку\n"
        L"  • Ламінування — %.2f грн за аркуш\n"
        L"  • Інтернет — %.2f грн за хвилину\n",
        kCopyPricePerPageUah, kLamPricePerSheetUah, kInternetPricePerMinUah
    );

    std::vector<HelpTopic> t;

    t.push_back({ L"Початок роботи",
        L"ІС «БібліоСервіс» — облік книг і носіїв, читачів, видачі, постачальників, заходів та платних послуг бібліотеки.\n\n"
        L"1. Під час запуску оберіть користувача зі списку. Для «адмін» і для кожного читача потрібен пароль (початковий пароль читача — 1234, змінити його можна в меню Файл → Змінити пароль).\n"
        L"2. Вгорі — вкладки розділів. Під ними — кнопки дій, нижче — пошук і фільтр.\n"
        L"3. Під таблицею показано опис поточного розділу.\n"
        L"4. У рядку стану внизу: версія, стан MySQL, поточний користувач і роль, кількість записів у розділі.\n"
        L"5. Змінити користувача можна без перезапуску: Файл → Змінити користувача (Ctrl+L).\n\n"
        L"Усі дії доступні і з меню, і з кнопок, а частина — з контекстного меню (права кнопка миші на рядку таблиці)." });

    t.push_back({ L"Ролі та права доступу",
        L"Client (читач)\n"
        L"  Перегляд, пошук, сортування, власна картка читача (бронювання та скасування броні).\n\n"
        L"Librarian (оператор)\n"
        L"  Усе, що Client, а також додавання і редагування записів, видача та повернення, картка будь-якого читача.\n\n"
        L"Administrator («адмін»)\n"
        L"  Усе, що Librarian, а також видалення записів, налаштування підключення MySQL та адміністративний діалог.\n\n"
        L"Дії, недоступні для вашої ролі, у меню та на панелі неактивні (сірі)." });

    t.push_back({ L"Розділи та версії",
        L"Набір вкладок залежить від обраної версії (меню Вигляд → Версія розділів, або список праворуч над таблицею):\n\n"
        L"  v1.0.0 — Книги, Читачі, Постачальники\n"
        L"  v2.0.0 — додатково CD/Відео/Аудіо, Конференції, Платні послуги\n"
        L"  v2.0.1 — додатково Журнал аудиту\n\n"
        L"Список читачів також формує перелік логінів у вікні входу.\n"
        L"Журнал аудиту поповнюється автоматично при видачі, поверненні та діях у картці читача." });

    t.push_back({ L"Пошук, фільтри, сортування",
        L"Пошук. Починайте вводити текст у поле над таблицею (Ctrl+F) — список відфільтровується одразу, пошук іде по всіх колонках розділу.\n\n"
        L"Фільтр. «Усі записи» — без обмежень; «Активні / 0.00» — записи зі статусом «Доступно», «Підтверджено», «Успішно», «OK» або з нульовою сумою; «Інші / Видано» — решта (наприклад, «Видано», «Заплановано»).\n"
        L"Кнопка «Скинути» очищає пошук і фільтр.\n\n"
        L"Сортування. Клацніть по заголовку колонки; повторне клацання змінює напрям (стрілка в заголовку). Числа сортуються як числа.\n\n"
        L"Подвійне клацання по рядку: оператор/адміністратор — редагування, читач — його картка.\n"
        L"Права кнопка миші — контекстне меню з діями для рядка." });

    t.push_back({ L"Видача та повернення",
        L"Дані про видачі, броні та залишки зберігаються в MySQL і спільні для всіх запущених екземплярів програми. Без підключення до MySQL видача й повернення недоступні.\n\n"
        L"Бронювання і видача (основний сценарій):\n"
        L"  1. Читач відкриває «Картка читача», обирає книгу чи диск і натискає «Зарезервувати». Заявка потрапляє в спільну базу.\n"
        L"  2. Оператор / адміністратор бачить заявки в розділі «Заявки» (Ctrl+B) або в картці читача й натискає «Підтвердити видачу».\n"
        L"  3. У момент підтвердження кількість примірників зменшується, позиція «падає» на читача, а строк (за замовчуванням 14 днів) рахується за годинником сервера.\n"
        L"  Якщо вільних примірників не залишилось (або заявку вже підтвердили на іншому комп'ютері) — програма повідомить про це, дані не зіпсуються.\n\n"
        L"Пряма видача без броні: розділ «Книги» або «CD/Відео/Аудіо» → виділіть позицію → «Видати» → читач і строк.\n\n"
        L"Повернення: «Повернути» у таблиці або «Прийняти повернення» в картці читача. Якщо позицію взяло кілька читачів, програма запропонує обрати потрібного.\n\n"
        L"Кожна операція записується в «Журнал аудиту».\n"
        L"Нова заявка видна іншим екземплярам після їх синхронізації (до 5 с) або після натискання «Оновити»." });

    t.push_back({ L"Картка читача та заявки",
        L"Картка показує реальні дані з MySQL: що в читача на руках (із датою повернення) і що він зарезервував. Прострочені позиції підсвічуються червоним і мають статус «ПРОСТРОЧЕНО».\n\n"
        L"Читач:\n"
        L"  • обирає позицію з каталогу (у дужках — розділ і кількість вільних примірників) і натискає «Зарезервувати»;\n"
        L"  • може «Скасувати бронь», доки її не підтверджено.\n\n"
        L"Оператор / адміністратор:\n"
        L"  • «Підтвердити видачу» — перетворює заявку на видачу;\n"
        L"  • «Відхилити заявку» — скасовує заявку;\n"
        L"  • «Прийняти повернення» — повертає позицію до фонду.\n\n"
        L"Щоб відкрити картку конкретного читача, виділіть його у розділі «Читачі» і натисніть «Картка читача».\n"
        L"Усі заявки всіх читачів — кнопка «Заявки» (Ctrl+B)." });

    t.push_back({ L"Прострочені видачі (контроль строків)",
        L"Відкриття: кнопка «Прострочені», меню Записи → Прострочені видачі або Ctrl+O (оператор / адміністратор). Доступно також у розділі «Журнал аудиту».\n\n"
        L"Пошук: введіть частину прізвища читача або назви видання — список відфільтровується одразу. Можна обмежити розділ («Книги», «CD/Відео/Аудіо»).\n"
        L"«Лише прострочені» — вимкніть, щоб побачити всі позиції на руках, зокрема ті, строк яких ще не минув (стовпець «Прострочено» покаже «через N дн.»).\n\n"
        L"Список впорядковано за кількістю днів прострочення (найбільші — зверху), прострочені рядки виділено червоним. Під таблицею — підсумок: скільки знайдено, скільки прострочено, найбільше прострочення.\n\n"
        L"«Прийняти повернення» повертає виділену позицію до фонду прямо з цього вікна; повернення простроченої книги записується в аудит із кількістю днів прострочення.\n"
        L"«Оновити з MySQL» підтягує зміни, зроблені на інших комп'ютерах." });

    t.push_back({ L"Платні послуги",
        std::wstring(L"Тарифи:\n") + tariffs +
        L"\nПри оформленні послуги оберіть її вид і введіть обсяг — тариф і суму буде розраховано автоматично.\n"
        L"Оформлення — кнопка «+ Додати» у розділі «Платні послуги» (доступно з версії 2.0.0)." });

    t.push_back({ L"MySQL та синхронізація",
        L"Кілька пристроїв працюють з однією базою MySQL; зміни одного пристрою з'являються на інших після синхронізації.\n\n"
        L"Налаштування: Файл → Налаштування MySQL (лише «адмін»). Задаються сервер, порт, назва бази, користувач, пароль, шлях до клієнта mysql та інтервал оновлення (за замовчуванням 5 с).\n"
        L"Для роботи потрібен клієнт командного рядка mysql (вкажіть повний шлях, якщо його немає в PATH).\n"
        L"Потрібні таблиці програма перевіряє і створює автоматично; повна схема — у файлі schema_v8.sql.\n\n"
        L"Стан у рядку стану:\n"
        L"  • MySQL: ONLINE — дані спільні для всіх пристроїв;\n"
        L"  • MySQL: LOCAL (офлайн) — використовуються локальні дані, зміни інші пристрої не бачать.\n\n"
        L"Синхронізація відбувається автоматично за таймером, а також вручну: Файл → Синхронізувати зараз (F5).\n"
        L"Виділений рядок і положення прокрутки при цьому зберігаються." });

    t.push_back({ L"Гарячі клавіші",
        L"  F1        — довідка (відкривається на темі поточного розділу)\n"
        L"  F5        — синхронізувати з MySQL\n"
        L"  Ctrl+N    — додати запис\n"
        L"  Ctrl+E    — змінити виділений запис\n"
        L"  Ctrl+F    — перейти в поле пошуку\n"
        L"  Ctrl+B    — заявки на видачу (бронювання)\n"
        L"  Ctrl+O    — прострочені видачі\n"
        L"  Ctrl+L    — змінити користувача\n"
        L"  Alt       — меню (підкреслені літери)\n"
        L"  Esc       — закрити довідку та діалоги" });

    t.push_back({ L"Облікові записи та паролі",
        L"Адміністратор: логін «адмін». Його пароль задано при встановленні й змінити його з програми не можна.\n\n"
        L"Читачі: кожен має особистий пароль. Для всіх читачів, що вже були в системі, початковий пароль — 1234.\n\n"
        L"Новий читач: адміністратор вводить пароль у формі додавання читача (розділ «Читачі» → «+ Додати»). Якщо залишити поле порожнім, буде встановлено 1234.\n\n"
        L"Зміна пароля (читач): Файл → Змінити пароль. Потрібно ввести поточний пароль, новий (щонайменше 4 символи) та підтвердження. Це доступно в усіх випусках програми.\n\n"
        L"Забули пароль: адміністратор виділяє читача в розділі «Читачі» і обирає Записи → Скинути пароль читача — програма запропонує 1234, його можна замінити.\n\n"
        L"Де зберігаються: у випусках 2.x — у базі MySQL у вигляді солоного хеша SHA-256 (самі паролі не зберігаються й не потрапляють у журнал); у випуску 1.0.0 — у пам'яті програми до її закриття.\n"
        L"У випусках 2.x для входу читача потрібне з'єднання з MySQL. Параметри підключення зберігаються між запусками (пароль бази — у зашифрованому вигляді), тому вхід читача працює одразу після запуску." });

    t.push_back({ L"Часті питання",
        L"Кнопка або пункт меню неактивні.\n"
        L"  Дія недоступна для вашої ролі — змініть користувача (Ctrl+L).\n\n"
        L"Видача не працює.\n"
        L"  Перейдіть у розділ «Книги» або «CD/Відео/Аудіо», виділіть позицію, перевірте, що є вільні примірники.\n\n"
        L"У рядку стану «MySQL: LOCAL».\n"
        L"  Перевірте Файл → Налаштування MySQL (потрібна роль «адмін»), запущений сервер і шлях до клієнта mysql. Причину збою показує F5.\n\n"
        L"Не бачу розділ «Журнал аудиту» / «Платні послуги».\n"
        L"  Оберіть версію 2.0.1 (Вигляд → Версія розділів)." });

    return t;
}

namespace detail {

struct HelpDlgState {
    std::vector<HelpTopic> topics;
    int initial{0};
};

inline void layoutHelpDlg(HWND hDlg) {
    RECT rc{};
    GetClientRect(hDlg, &rc);
    const int m = 10, list_w = 190, btn_w = 96, btn_h = 28;
    const int w = rc.right;
    const int h = rc.bottom;
    const int body_h = h - 3 * m - btn_h;
    if (HWND c = GetDlgItem(hDlg, IDC_HELP_LIST)) {
        MoveWindow(c, m, m, list_w, body_h, TRUE);
    }
    if (HWND c = GetDlgItem(hDlg, IDC_HELP_TEXT)) {
        MoveWindow(c, 2 * m + list_w, m, w - list_w - 3 * m, body_h, TRUE);
    }
    if (HWND c = GetDlgItem(hDlg, IDOK)) {
        MoveWindow(c, w - m - btn_w, h - m - btn_h, btn_w, btn_h, TRUE);
    }
}

inline void showHelpTopic(HWND hDlg, const HelpDlgState* st, int idx) {
    if (!st || idx < 0 || idx >= static_cast<int>(st->topics.size())) {
        return;
    }
    const HelpTopic& tp = st->topics[static_cast<size_t>(idx)];
    const std::wstring text = helpCrlf(tp.title + L"\n\n" + tp.body);
    SetDlgItemTextW(hDlg, IDC_HELP_TEXT, text.c_str());
    SendDlgItemMessageW(hDlg, IDC_HELP_TEXT, EM_SETSEL, 0, 0);
}

inline INT_PTR CALLBACK HelpDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<HelpDlgState*>(GetWindowLongPtrW(hDlg, GWLP_USERDATA));
    switch (msg) {
        case WM_INITDIALOG: {
            st = reinterpret_cast<HelpDlgState*>(lParam);
            SetWindowLongPtrW(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            SetWindowTextW(hDlg, L"Довідка — ІС «БібліоСервіс»");
            HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hDlg, GWLP_HINSTANCE));

            HWND hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                0, 0, 10, 10, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_HELP_LIST)), hInst, nullptr);
            CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                0, 0, 10, 10, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_HELP_TEXT)), hInst, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Закрити",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                0, 0, 10, 10, hDlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDOK)), hInst, nullptr);

            for (const auto& tp : st->topics) {
                SendMessageW(hList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(tp.title.c_str()));
            }
            applyUiFont(hDlg);
            layoutHelpDlg(hDlg);

            int initial = st->initial;
            if (initial < 0 || initial >= static_cast<int>(st->topics.size())) {
                initial = 0;
            }
            SendMessageW(hList, LB_SETCURSEL, static_cast<WPARAM>(initial), 0);
            showHelpTopic(hDlg, st, initial);
            return TRUE;
        }
        case WM_SIZE:
            layoutHelpDlg(hDlg);
            return TRUE;
        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 560;
            mmi->ptMinTrackSize.y = 360;
            return TRUE;
        }
        case WM_CTLCOLORSTATIC: {
            if (reinterpret_cast<HWND>(lParam) == GetDlgItem(hDlg, IDC_HELP_TEXT)) {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                SetBkColor(hdc, GetSysColor(COLOR_WINDOW));
                SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));
                return reinterpret_cast<INT_PTR>(GetSysColorBrush(COLOR_WINDOW));
            }
            break;
        }
        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            if (id == IDC_HELP_LIST && HIWORD(wParam) == LBN_SELCHANGE) {
                const int sel = static_cast<int>(SendDlgItemMessageW(hDlg, IDC_HELP_LIST, LB_GETCURSEL, 0, 0));
                showHelpTopic(hDlg, st, sel);
                return TRUE;
            }
            if (id == IDOK || id == IDCANCEL) {
                EndDialog(hDlg, IDOK);
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}

} // namespace detail

inline void showHelpForm(HWND hParent, int topic_index = 0) {
    detail::HelpDlgState state{};
    state.topics = buildHelpTopics();
    state.initial = topic_index;

    alignas(4) unsigned char tmpl_buf[sizeof(DLGTEMPLATE) + 16]{};
    auto* dt = reinterpret_cast<DLGTEMPLATE*>(tmpl_buf);
    dt->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME;
    dt->cdit = 0;
    dt->cx = 440;
    dt->cy = 270;

    DialogBoxIndirectParamW(
        GetModuleHandleW(nullptr),
        dt,
        hParent,
        detail::HelpDlgProc,
        reinterpret_cast<LPARAM>(&state)
    );
}

// Тема довідки, що відповідає поточному розділу (F1 / кнопка «Довідка»)
inline int helpTopicForSection(const std::wstring& tab_name) noexcept {
    if (tab_name == L"Книги" || tab_name == L"CD/Відео/Аудіо") return 4;
    if (tab_name == L"Читачі") return 5;
    if (tab_name == L"Журнал аудиту") return 6;
    if (tab_name == L"Платні послуги") return 7;
    return 2;
}

inline void showAdminDialog(HWND hParent, const std::wstring& user_name = L"адмін") {
    wchar_t admin_msg[512]{};
    swprintf_s(
        admin_msg,
        L"Адміністративний діалог — ІС «БібліоСервіс»\n\n"
        L"• Активний оператор: %s (Administrator)\n"
        L"• Тарифи: копіювання 2.50 грн/стор., ламінування 15.00 грн/арк., Інтернет 0.50 грн/хв\n"
        L"• Контроль журналу аудиту та синхронізації через MySQL",
        user_name.c_str()
    );
    MessageBoxW(hParent, admin_msg, L"Адміністрування", MB_OK | MB_ICONINFORMATION);
}

inline void showReportDialog(HWND hParent, const TabSectionContent& section, ReleaseVersion ver) {
    wchar_t report_msg[512]{};
    swprintf_s(
        report_msg,
        L"Звіт за розділом «%s» (версія %s)\n\nКількість записів: %zu\nКолонки: %s | %s | %s | %s | %s",
        section.tab_name.c_str(),
        versionToLabel(ver),
        section.rows.size(),
        section.col1.c_str(),
        section.col2.c_str(),
        section.col3.c_str(),
        section.col4.c_str(),
        section.col5.c_str()
    );
    MessageBoxW(hParent, report_msg, L"Формування звіту", MB_OK | MB_ICONINFORMATION);
}

inline bool showRecordOrServiceDialog(
    HWND hParent,
    const TabSectionContent& section,
    bool is_edit,
    const TabRowData* existing_row,
    RecordDialogPayload& out_data
) {
    out_data.saved = false;

    const bool is_service = (section.tab_name == L"Платні послуги");
    detail::InputDlgState state{};
    state.tab_name = section.tab_name;
    state.lbl_f1 = section.lbl_f1;
    state.lbl_f2 = section.lbl_f2;
    state.lbl_f3 = section.lbl_f3;
    state.lbl_f4 = section.lbl_f4;
    state.lbl_f5 = section.lbl_f5;
    if (existing_row) {
        state.seed_row = *existing_row;
    }
    state.is_service = is_service;
    state.is_edit = is_edit;
    state.ask_password = (!is_edit && section.tab_name == L"Читачі");
    state.out = &out_data;
    state.title_caption = is_service
        ? (is_edit ? L"Редагування платної послуги" : L"Оформлення платної послуги")
        : (is_edit ? (L"Редагування запису — " + section.tab_name) : (L"Новий запис — " + section.tab_name));

    alignas(4) unsigned char tmpl_buf[sizeof(DLGTEMPLATE) + 16]{};
    auto* dt = reinterpret_cast<DLGTEMPLATE*>(tmpl_buf);
    dt->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    dt->cdit = 0;
    dt->x = 0;
    dt->y = 0;
    dt->cx = 305;
    dt->cy = (is_service || state.ask_password) ? 148 : 132;

    const INT_PTR res = DialogBoxIndirectParamW(
        GetModuleHandleW(nullptr),
        dt,
        hParent,
        detail::RecordInputDlgProc,
        reinterpret_cast<LPARAM>(&state)
    );
    return (res == IDOK && out_data.saved);
}

inline void applyRoleAccess(HWND hMain, Role role) {
    const bool is_admin = (role == Role::Administrator);
    const bool can_edit = (role == Role::Administrator || role == Role::Librarian);

    EnableWindow(GetDlgItem(hMain, IDC_BTN_ADD), can_edit ? TRUE : FALSE);
    EnableWindow(GetDlgItem(hMain, IDC_BTN_EDIT), can_edit ? TRUE : FALSE);
    EnableWindow(GetDlgItem(hMain, IDC_BTN_DELETE), is_admin ? TRUE : FALSE);
    EnableWindow(GetDlgItem(hMain, IDC_BTN_ISSUE_LOAN), can_edit ? TRUE : FALSE);
    EnableWindow(GetDlgItem(hMain, IDC_BTN_RETURN_LOAN), can_edit ? TRUE : FALSE);
    EnableWindow(GetDlgItem(hMain, IDC_BTN_RESERVATIONS), can_edit ? TRUE : FALSE);
    EnableWindow(GetDlgItem(hMain, IDC_BTN_OVERDUE), can_edit ? TRUE : FALSE);
    if (HMENU hMenu = GetMenu(hMain)) {
        const UINT on = MF_BYCOMMAND | MF_ENABLED;
        const UINT off = MF_BYCOMMAND | MF_GRAYED;
        EnableMenuItem(hMenu, IDC_BTN_ADD, can_edit ? on : off);
        EnableMenuItem(hMenu, IDC_BTN_EDIT, can_edit ? on : off);
        EnableMenuItem(hMenu, IDC_BTN_DELETE, is_admin ? on : off);
        EnableMenuItem(hMenu, IDC_BTN_RESET_PASSWORD, is_admin ? on : off);
        EnableMenuItem(hMenu, IDC_BTN_CHANGE_PASSWORD, (role == Role::Client) ? on : off);
        EnableMenuItem(hMenu, IDC_BTN_ISSUE_LOAN, can_edit ? on : off);
        EnableMenuItem(hMenu, IDC_BTN_RETURN_LOAN, can_edit ? on : off);
        EnableMenuItem(hMenu, IDC_BTN_RESERVATIONS, can_edit ? on : off);
        EnableMenuItem(hMenu, IDC_BTN_OVERDUE, can_edit ? on : off);
        EnableMenuItem(hMenu, IDC_BTN_MYSQL_CFG, is_admin ? on : off);
        DrawMenuBar(hMain);
    }

    HWND hAdmin = GetDlgItem(hMain, IDC_BTN_ADMIN);
    if (hAdmin) {
        ShowWindow(hAdmin, SW_SHOW);
        EnableWindow(hAdmin, TRUE);
    }
}

inline void rebuildTabItems(HWND hMain, const std::vector<TabSectionContent>& sections, ReleaseVersion ver, int selected_vis_idx) {
    HWND hTab = GetDlgItem(hMain, IDC_TAB_SECTIONS);
    if (!hTab) {
        return;
    }
    TabCtrl_DeleteAllItems(hTab);

    const int v_idx = versionToIndex(ver);
    int item_pos = 0;
    for (const auto& sec : sections) {
        if (sec.min_version_index <= v_idx) {
            TCITEMW tie{};
            tie.mask = TCIF_TEXT;
            tie.pszText = const_cast<LPWSTR>(sec.tab_name.c_str());
            TabCtrl_InsertItem(hTab, item_pos++, &tie);
        }
    }

    if (item_pos > 0) {
        const int clamped = std::clamp(selected_vis_idx, 0, item_pos - 1);
        TabCtrl_SetCurSel(hTab, clamped);
    }
}

inline void configureListColumns(HWND hList, const TabSectionContent& sec) {
    while (ListView_DeleteColumn(hList, 0)) {
    }

    const wchar_t* cols[] = {
        sec.col_id.c_str(),
        sec.col1.c_str(),
        sec.col2.c_str(),
        sec.col3.c_str(),
        sec.col4.c_str(),
        sec.col5.c_str()
    };
    const int widths[] = { 55, 235, 140, 145, 115, 130 };
    for (int c = 0; c < 6; ++c) {
        LVCOLUMNW lvc{};
        lvc.mask = LVCF_TEXT | LVCF_WIDTH;
        lvc.cx = widths[c];
        lvc.pszText = const_cast<LPWSTR>(cols[c]);
        ListView_InsertColumn(hList, c, &lvc);
    }
}

inline void appendRowToList(HWND hList, const TabRowData& row) {
    LVITEMW item{};
    item.mask = LVIF_TEXT | LVIF_PARAM;
    item.lParam = row.id;
    item.iItem = ListView_GetItemCount(hList);

    wchar_t id_buf[32]{};
    swprintf_s(id_buf, L"%d", row.id);
    item.pszText = id_buf;
    const int row_idx = ListView_InsertItem(hList, &item);
    if (row_idx < 0) {
        return;
    }

    ListView_SetItemText(hList, row_idx, 1, const_cast<LPWSTR>(row.field1.c_str()));
    ListView_SetItemText(hList, row_idx, 2, const_cast<LPWSTR>(row.field2.c_str()));
    ListView_SetItemText(hList, row_idx, 3, const_cast<LPWSTR>(row.field3.c_str()));
    ListView_SetItemText(hList, row_idx, 4, const_cast<LPWSTR>(row.field4.c_str()));
    ListView_SetItemText(hList, row_idx, 5, const_cast<LPWSTR>(row.field5.c_str()));
}

// ---- Вибір рядка та сортування ----
// Індекс у ListView != індекс у section.rows (коли діє пошук/фільтр/сортування),
// тому рядок розпізнається за ID, який зберігається в LVITEM::lParam.
inline int getSelectedRowId(HWND hList) {
    if (!hList) {
        return -1;
    }
    const int sel = ListView_GetNextItem(hList, -1, LVNI_SELECTED);
    if (sel < 0) {
        return -1;
    }
    LVITEMW it{};
    it.mask = LVIF_PARAM;
    it.iItem = sel;
    if (!ListView_GetItem(hList, &it)) {
        return -1;
    }
    return static_cast<int>(it.lParam);
}

inline int findSelectedRowIndex(HWND hList, const TabSectionContent& sec) {
    const int id = getSelectedRowId(hList);
    if (id < 0) {
        return -1;
    }
    for (size_t i = 0; i < sec.rows.size(); ++i) {
        if (sec.rows[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

inline void selectRowById(HWND hList, int id) {
    if (!hList || id < 0) {
        return;
    }
    LVFINDINFOW fi{};
    fi.flags = LVFI_PARAM;
    fi.lParam = id;
    const int idx = ListView_FindItem(hList, -1, &fi);
    if (idx >= 0) {
        ListView_SetItemState(hList, idx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(hList, idx, FALSE);
    }
}

struct ListSortCtx {
    HWND hList;
    int col;
    bool asc;
};

inline bool parseLeadingNumber(const wchar_t* text, double& out) {
    std::wstring cleaned;
    for (const wchar_t* p = text; *p; ++p) {
        if (*p != L' ' && *p != 0x00A0) {
            cleaned += *p;
        }
    }
    if (cleaned.empty()) {
        return false;
    }
    const wchar_t c0 = cleaned[0];
    if (!(iswdigit(c0) || c0 == L'-' || c0 == L'+' || c0 == L'.')) {
        return false;
    }
    wchar_t* end = nullptr;
    out = wcstod(cleaned.c_str(), &end);
    return end != cleaned.c_str();
}

inline int CALLBACK listCompareProc(LPARAM a, LPARAM b, LPARAM param) {
    auto* sc = reinterpret_cast<ListSortCtx*>(param);
    wchar_t ta[260]{};
    wchar_t tb[260]{};
    ListView_GetItemText(sc->hList, static_cast<int>(a), sc->col, ta, 260);
    ListView_GetItemText(sc->hList, static_cast<int>(b), sc->col, tb, 260);
    int r = 0;
    double na = 0.0, nb = 0.0;
    if (parseLeadingNumber(ta, na) && parseLeadingNumber(tb, nb) && na != nb) {
        r = (na < nb) ? -1 : 1;
    } else {
        r = CompareStringW(LOCALE_USER_DEFAULT, NORM_IGNORECASE, ta, -1, tb, -1) - CSTR_EQUAL;
    }
    return sc->asc ? r : -r;
}

inline void sortListByColumn(HWND hList, int col, bool asc) {
    if (!hList || col < 0) {
        return;
    }
    ListSortCtx sc{ hList, col, asc };
    ListView_SortItemsEx(hList, listCompareProc, reinterpret_cast<LPARAM>(&sc));

    HWND hHeader = ListView_GetHeader(hList);
    if (hHeader) {
        const int n = Header_GetItemCount(hHeader);
        for (int i = 0; i < n; ++i) {
            HDITEMW hdi{};
            hdi.mask = HDI_FORMAT;
            if (Header_GetItem(hHeader, i, &hdi)) {
                hdi.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
                if (i == col) {
                    hdi.fmt |= asc ? HDF_SORTUP : HDF_SORTDOWN;
                }
                Header_SetItem(hHeader, i, &hdi);
            }
        }
    }
}

inline std::wstring toLowerW(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(towlower(ch));
    });
    return s;
}

inline bool matchesFilterAndQuery(const TabRowData& r, int filter_idx, const std::wstring& query_lower) {
    if (!query_lower.empty()) {
        const std::wstring hay = toLowerW(
            r.field1 + L" " + r.field2 + L" " + r.field3 + L" " + r.field4 + L" " + r.field5
        );
        if (hay.find(query_lower) == std::wstring::npos) {
            return false;
        }
    }

    if (filter_idx == 1) {
        return r.field5.find(L"Доступно") != std::wstring::npos ||
               r.field5.find(L"Підтверджено") != std::wstring::npos ||
               r.field5.find(L"Успішно") != std::wstring::npos ||
               r.field5.find(L"OK") != std::wstring::npos ||
               r.field5 == L"0.00";
    }
    if (filter_idx == 2) {
        return r.field5.find(L"Видано") != std::wstring::npos ||
               r.field5.find(L"Заплановано") != std::wstring::npos ||
               r.field5 != L"0.00";
    }
    return true;
}

inline void populateTabView(
    HWND hWnd,
    const std::vector<TabSectionContent>& sections,
    int visible_tab_idx,
    ReleaseVersion ver,
    const std::wstring& current_user,
    Role current_role,
    bool mysql_online,
    const std::wstring& search_query = L"",
    int filter_idx = 0
) {
    const TabSectionContent* sec_ptr = getVisibleSectionAt(sections, ver, visible_tab_idx);
    if (!sec_ptr) {
        return;
    }
    const TabSectionContent& sec = *sec_ptr;
    const std::wstring q_lower = toLowerW(search_query);

    size_t shown_count = 0;
    HWND hList = GetDlgItem(hWnd, IDC_LIST_RECORDS);
    if (hList) {
        SendMessageW(hList, WM_SETREDRAW, FALSE, 0);
        ListView_DeleteAllItems(hList);
        configureListColumns(hList, sec);
        for (const auto& r : sec.rows) {
            if (matchesFilterAndQuery(r, filter_idx, q_lower)) {
                appendRowToList(hList, r);
                ++shown_count;
            }
        }
        SendMessageW(hList, WM_SETREDRAW, TRUE, 0);
        InvalidateRect(hList, nullptr, TRUE);
    }

    HWND hNotes = GetDlgItem(hWnd, IDC_EDIT_NOTES);
    if (hNotes) {
        SetWindowTextW(hNotes, sec.description.c_str());
    }

    HWND hStatus = GetDlgItem(hWnd, IDC_STATUS_BAR);
    if (hStatus) {
        wchar_t part[320]{};
        swprintf_s(part, L" %s  v%s", APP_NAME_STR, versionToLabel(ver));
        SendMessageW(hStatus, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(part));
#if BIBLIO_FEATURE_MYSQL
        SendMessageW(hStatus, SB_SETTEXTW, 1,
            reinterpret_cast<LPARAM>(mysql_online ? L" MySQL: ONLINE" : L" MySQL: LOCAL (офлайн)"));
#else
        SendMessageW(hStatus, SB_SETTEXTW, 1, reinterpret_cast<LPARAM>(L" Дані: локальні"));
#endif
        swprintf_s(part, L" %s (%s)", current_user.c_str(), roleToLabel(current_role));
        SendMessageW(hStatus, SB_SETTEXTW, 2, reinterpret_cast<LPARAM>(part));
        swprintf_s(part, L" %s: %zu з %zu", sec.tab_name.c_str(), shown_count, sec.rows.size());
        SendMessageW(hStatus, SB_SETTEXTW, 3, reinterpret_cast<LPARAM>(part));
    }
}

inline HMENU& versionSubMenuHandle() {
    static HMENU h = nullptr;
    return h;
}

inline HMENU createMainMenu() {
    HMENU bar = CreateMenu();

    HMENU file = CreatePopupMenu();
    AppendMenuW(file, MF_STRING, IDC_BTN_RELOGIN, L"Змінити &користувача…\tCtrl+L");
    AppendMenuW(file, MF_STRING, IDC_BTN_CHANGE_PASSWORD, L"Змінити &пароль…");
    AppendMenuW(file, MF_STRING, IDC_BTN_ADMIN, L"&Адміністрування…");
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
#if BIBLIO_FEATURE_MYSQL
    AppendMenuW(file, MF_STRING, IDC_BTN_MYSQL_CFG, L"Налаштування &MySQL…");
    AppendMenuW(file, MF_STRING, IDC_BTN_SYNC_NOW, L"&Синхронізувати зараз\tF5");
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
#endif
    AppendMenuW(file, MF_STRING, IDM_EXIT, L"&Вихід");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(file), L"&Файл");

    HMENU rec = CreatePopupMenu();
    AppendMenuW(rec, MF_STRING, IDC_BTN_ADD, L"&Додати…\tCtrl+N");
    AppendMenuW(rec, MF_STRING, IDC_BTN_EDIT, L"&Змінити…\tCtrl+E");
    AppendMenuW(rec, MF_STRING, IDC_BTN_DELETE, L"Ви&далити");
    AppendMenuW(rec, MF_STRING, IDC_BTN_RESET_PASSWORD, L"Скинути па&роль читача…");
    AppendMenuW(rec, MF_SEPARATOR, 0, nullptr);
#if BIBLIO_FEATURE_LOANS
    AppendMenuW(rec, MF_STRING, IDC_BTN_ISSUE_LOAN, L"&Видати читачу…");
    AppendMenuW(rec, MF_STRING, IDC_BTN_RETURN_LOAN, L"&Повернути до фонду");
#endif
#if BIBLIO_FEATURE_READER_CARD
    AppendMenuW(rec, MF_STRING, IDC_BTN_READER_CARD, L"Картка &читача…");
#endif
#if BIBLIO_FEATURE_RESERVATIONS
    AppendMenuW(rec, MF_STRING, IDC_BTN_RESERVATIONS, L"&Заявки на видачу (бронювання)…\tCtrl+B");
#endif
#if BIBLIO_FEATURE_OVERDUE
    AppendMenuW(rec, MF_STRING, IDC_BTN_OVERDUE, L"П&рострочені видачі…\tCtrl+O");
#endif
#if BIBLIO_FEATURE_LOANS
    AppendMenuW(rec, MF_SEPARATOR, 0, nullptr);
#endif
    AppendMenuW(rec, MF_STRING, IDC_BTN_REPORT, L"&Звіт по розділу…");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(rec), L"&Записи");

    HMENU view = CreatePopupMenu();
#if BIBLIO_VERSION_SWITCHER
    HMENU ver = CreatePopupMenu();
    AppendMenuW(ver, MF_STRING, IDM_VER_100, L"Версія 1.0.0");
    AppendMenuW(ver, MF_STRING, IDM_VER_200, L"Версія 2.0.0");
    AppendMenuW(ver, MF_STRING, IDM_VER_201, L"Версія 2.0.1");
    versionSubMenuHandle() = ver;
    AppendMenuW(view, MF_POPUP, reinterpret_cast<UINT_PTR>(ver), L"&Версія розділів");
    AppendMenuW(view, MF_SEPARATOR, 0, nullptr);
#endif
    AppendMenuW(view, MF_STRING, IDM_FOCUS_SEARCH, L"&Пошук\tCtrl+F");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(view), L"&Вигляд");

    HMENU help = CreatePopupMenu();
#if BIBLIO_FEATURE_HELP
    AppendMenuW(help, MF_STRING, IDC_BTN_HELP, L"&Довідка\tF1");
    AppendMenuW(help, MF_SEPARATOR, 0, nullptr);
#endif
    AppendMenuW(help, MF_STRING, IDC_BTN_ABOUT, L"&Про програму…");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(help), L"&Довідка");

    return bar;
}

inline HACCEL createMainAccelerators() {
    std::vector<ACCEL> acc;
    auto add = [&](BYTE flags, WORD key, int cmd) {
        ACCEL a{};
        a.fVirt = flags;
        a.key = key;
        a.cmd = static_cast<WORD>(cmd);
        acc.push_back(a);
    };
#if BIBLIO_FEATURE_HELP
    add(FVIRTKEY, VK_F1, IDC_BTN_HELP);
#endif
#if BIBLIO_FEATURE_MYSQL
    add(FVIRTKEY, VK_F5, IDC_BTN_SYNC_NOW);
#endif
    add(FVIRTKEY | FCONTROL, 'N', IDC_BTN_ADD);
    add(FVIRTKEY | FCONTROL, 'E', IDC_BTN_EDIT);
    add(FVIRTKEY | FCONTROL, 'F', IDM_FOCUS_SEARCH);
    add(FVIRTKEY | FCONTROL, 'L', IDC_BTN_RELOGIN);
#if BIBLIO_FEATURE_RESERVATIONS
    add(FVIRTKEY | FCONTROL, 'B', IDC_BTN_RESERVATIONS);
#endif
#if BIBLIO_FEATURE_OVERDUE
    add(FVIRTKEY | FCONTROL, 'O', IDC_BTN_OVERDUE);
#endif
    return CreateAcceleratorTableW(acc.data(), static_cast<int>(acc.size()));
}

inline void moveCtl(HWND hWnd, int id, int x, int y, int w, int h) {
    if (HWND c = GetDlgItem(hWnd, id)) {
        MoveWindow(c, x, y, w, h, TRUE);
    }
}

inline void layoutMainWindow(HWND hWnd) {
    RECT rc{};
    GetClientRect(hWnd, &rc);
    const int W = rc.right;
    const int H = rc.bottom;
    const int m = 12;

    int status_h = 0;
    if (HWND hStatus = GetDlgItem(hWnd, IDC_STATUS_BAR)) {
        SendMessageW(hStatus, WM_SIZE, 0, 0);
        RECT sr{};
        GetWindowRect(hStatus, &sr);
        status_h = sr.bottom - sr.top;
        const int w1 = 150, w2 = 240, w3 = 210;
        int edges[4] = { W - w3 - w2 - w1, W - w3 - w2, W - w3, -1 };
        SendMessageW(hStatus, SB_SETPARTS, 4, reinterpret_cast<LPARAM>(edges));
    }

    moveCtl(hWnd, IDC_TAB_SECTIONS, m, 8, W - 2 * m, 26);

    struct BtnSpec { int id; int w; };
    const BtnSpec btns[] = {
        { IDC_BTN_ADD, 92 }, { IDC_BTN_EDIT, 86 }, { IDC_BTN_DELETE, 90 },
        { IDC_BTN_ISSUE_LOAN, 76 }, { IDC_BTN_RETURN_LOAN, 92 },
        { IDC_BTN_READER_CARD, 120 }, { IDC_BTN_REPORT, 70 },
        { IDC_BTN_RESERVATIONS, 78 }, { IDC_BTN_OVERDUE, 100 }
    };
    int x = m;
    for (const auto& b : btns) {
        if (!GetDlgItem(hWnd, b.id)) {
            continue;   // кнопки немає у цьому випуску
        }
        moveCtl(hWnd, b.id, x, 42, b.w, 28);
        x += b.w + 6;
    }

    const int ver_w = 130;
    const int search_w = std::clamp(W / 3, 180, 320);
    moveCtl(hWnd, IDC_EDIT_SEARCH, m, 80, search_w, 24);
    moveCtl(hWnd, IDC_COMBO_FILTER, m + search_w + 8, 80, 170, 200);
    moveCtl(hWnd, IDC_BTN_APPLY, m + search_w + 8 + 170 + 8, 80, 90, 24);
    moveCtl(hWnd, IDC_COMBO_VERSION, W - m - ver_w, 80, ver_w, 200);

    const int notes_h = 64;
    const int notes_y = H - status_h - 8 - notes_h;
    const int list_y = 114;
    const int list_h = std::max(80, notes_y - 8 - list_y);
    moveCtl(hWnd, IDC_LIST_RECORDS, m, list_y, W - 2 * m, list_h);
    moveCtl(hWnd, IDC_EDIT_NOTES, m, notes_y, W - 2 * m, notes_h);
}

inline void showRecordsContextMenu(HWND hWnd, POINT pt, Role role) {
    const bool can_edit = (role != Role::Client);
    HMENU m = CreatePopupMenu();
    auto add = [&](UINT id, const wchar_t* text, bool enabled) {
        AppendMenuW(m, MF_STRING | (enabled ? MF_ENABLED : MF_GRAYED), id, text);
    };
    add(IDC_BTN_EDIT, L"Змінити…", can_edit);
    add(IDC_BTN_DELETE, L"Видалити", role == Role::Administrator);
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
#if BIBLIO_FEATURE_LOANS
    add(IDC_BTN_ISSUE_LOAN, L"Видати читачу…", can_edit);
    add(IDC_BTN_RETURN_LOAN, L"Повернути до фонду", can_edit);
#endif
#if BIBLIO_FEATURE_READER_CARD
    add(IDC_BTN_READER_CARD, L"Картка читача…", true);
#endif
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    add(IDC_BTN_REPORT, L"Звіт по розділу…", true);
    SetForegroundWindow(hWnd);
    TrackPopupMenu(m, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hWnd, nullptr);
    DestroyMenu(m);
}

struct MainWindowContext {
    MainWindowContext() = default;
    int sort_col{-1};
    bool sort_asc{true};
    std::vector<TabSectionContent> sections{};
    ReleaseVersion active_version{kBuildRelease};
    int active_visible_tab{0};
    int next_id{200};
    std::wstring current_user{L"адмін"};
    Role current_role{Role::Administrator};
    db::MySqlSyncGateway mysql_gateway{};
    CredentialService credentials{};
    bool mysql_online{false};
    int modal_depth{0};   // > 0, поки відкрито модальний діалог: таймерна синхронізація не чіпає дані
};

struct ModalGuard {
    MainWindowContext* c;
    explicit ModalGuard(MainWindowContext* ctx) : c(ctx) { if (c) { ++c->modal_depth; } }
    ~ModalGuard() { if (c) { --c->modal_depth; } }
    ModalGuard(const ModalGuard&) = delete;
    ModalGuard& operator=(const ModalGuard&) = delete;
};

inline void syncFromMySqlIfAvailable(MainWindowContext* ctx) {
    if (!ctx) {
        return;
    }
    std::vector<db::RemoteReaderEntry> remote_readers;
    std::vector<db::RemoteRowRecord> remote_rows;

    bool ok = ctx->mysql_gateway.fetchReaders(remote_readers) && ctx->mysql_gateway.fetchAllRecords(remote_rows);
    if (!ok) {
        if (ctx->mysql_gateway.ensureSchema()) {
            ok = ctx->mysql_gateway.fetchReaders(remote_readers) && ctx->mysql_gateway.fetchAllRecords(remote_rows);
        }
    }

    if (ok) {
        ctx->mysql_online = true;
        if (!remote_readers.empty()) {
            applyRemoteReadersToSections(ctx->sections, remote_readers);
        }
        if (!remote_rows.empty()) {
            applyRemoteRecordsToSections(ctx->sections, remote_rows);
            for (const auto& rr : remote_rows) {
                if (rr.id >= ctx->next_id) {
                    ctx->next_id = rr.id + 1;
                }
            }
        }
    } else {
        ctx->mysql_online = false;
    }
}

inline std::wstring formatNowDateTime() {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t buf[40]{};
    swprintf_s(buf, L"%02u.%02u.%04u %02u:%02u:%02u", st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute, st.wSecond);
    return buf;
}

// Запис у «Журнал аудиту». Рядок зберігається в MySQL (id призначає сервер, тому екземпляри програми
// не конфліктують за ідентифікаторами) і одразу з'являється в локальному списку.
inline void appendAuditEvent(MainWindowContext* ctx, const std::wstring& event_text, const std::wstring& result_text) {
    if (!ctx) {
        return;
    }
    db::RemoteRowRecord rec{};
    rec.id = 0;
    rec.section_name = L"Журнал аудиту";
    rec.field1 = event_text;
    rec.field2 = ctx->current_user;
    rec.field3 = roleToLabel(ctx->current_role);
    rec.field4 = formatNowDateTime();
    rec.field5 = result_text;
    rec.updated_by = ctx->current_user;

    int assigned_id = 0;
    if (ctx->mysql_online) {
        ctx->mysql_gateway.upsertRecord(rec, &assigned_id);
    }
    if (TabSectionContent* audit_sec = getMutableSectionByName(ctx->sections, L"Журнал аудиту")) {
        audit_sec->rows.push_back(TabRowData{
            assigned_id > 0 ? assigned_id : ctx->next_id++,
            rec.field1, rec.field2, rec.field3, rec.field4, rec.field5
        });
    }
}

inline void refreshMainView(HWND hWnd, MainWindowContext* ctx) {
    if (!ctx) {
        return;
    }
    const int vis_cnt = countVisibleSections(ctx->sections, ctx->active_version);
    ctx->active_visible_tab = std::clamp(ctx->active_visible_tab, 0, vis_cnt - 1);

    HWND hVerCombo = GetDlgItem(hWnd, IDC_COMBO_VERSION);
    if (hVerCombo) {
        SendMessageW(hVerCombo, CB_SETCURSEL, static_cast<WPARAM>(versionToIndex(ctx->active_version)), 0);
    }

    rebuildTabItems(hWnd, ctx->sections, ctx->active_version, ctx->active_visible_tab);

    const std::wstring query = getControlTextW(hWnd, IDC_EDIT_SEARCH);
    HWND hFilter = GetDlgItem(hWnd, IDC_COMBO_FILTER);
    const int filter_idx = hFilter ? static_cast<int>(SendMessageW(hFilter, CB_GETCURSEL, 0, 0)) : 0;

    applyRoleAccess(hWnd, ctx->current_role);

    // Зберігаємо виділення та прокрутку, щоб таймерна синхронізація не «збивала» вибір
    HWND hList = GetDlgItem(hWnd, IDC_LIST_RECORDS);
    const int prev_selected_id = getSelectedRowId(hList);
    const int prev_top = hList ? ListView_GetTopIndex(hList) : 0;

    populateTabView(
        hWnd,
        ctx->sections,
        ctx->active_visible_tab,
        ctx->active_version,
        ctx->current_user,
        ctx->current_role,
        ctx->mysql_online,
        query,
        filter_idx
    );

    if (hList) {
        if (ctx->sort_col >= 0) {
            sortListByColumn(hList, ctx->sort_col, ctx->sort_asc);
        }
        const int cnt = ListView_GetItemCount(hList);
        if (prev_top > 0 && cnt > 0) {
            ListView_EnsureVisible(hList, std::min(cnt - 1, prev_top + ListView_GetCountPerPage(hList) - 1), FALSE);
        }
        selectRowById(hList, prev_selected_id);
    }

    if (HMENU hVer = versionSubMenuHandle()) {
        CheckMenuRadioItem(hVer, IDM_VER_100, IDM_VER_201,
            static_cast<UINT>(IDM_VER_100 + versionToIndex(ctx->active_version)), MF_BYCOMMAND);
    }
}

inline LRESULT CALLBACK MainFormProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* ctx = reinterpret_cast<MainWindowContext*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));

    switch (msg) {
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            auto* created_ctx = new MainWindowContext{};
            created_ctx->sections = buildTabSections();
            created_ctx->active_version = kBuildRelease;
            created_ctx->active_visible_tab = 0;
            SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(created_ctx));
            ctx = created_ctx;
#if BIBLIO_FEATURE_MYSQL
            created_ctx->mysql_gateway.setConfig(db::loadMySqlConfig());   // налаштування підключення зберігаються між запусками
            created_ctx->credentials.bindGateway(&created_ctx->mysql_gateway);
#endif

            INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_TAB_CLASSES | ICC_BAR_CLASSES };
            InitCommonControlsEx(&icc);

            auto mk = [&](DWORD ex, const wchar_t* cls, const wchar_t* text, DWORD style, int cid) -> HWND {
                return CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10,
                    hWnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(cid)), cs->hInstance, nullptr);
            };

            mk(0, WC_TABCONTROLW, L"", TCS_TABS, IDC_TAB_SECTIONS);

            mk(0, L"BUTTON", L"+ Додати",      BS_PUSHBUTTON | WS_TABSTOP, IDC_BTN_ADD);
            mk(0, L"BUTTON", L"Змінити",       BS_PUSHBUTTON | WS_TABSTOP, IDC_BTN_EDIT);
            mk(0, L"BUTTON", L"Видалити",      BS_PUSHBUTTON | WS_TABSTOP, IDC_BTN_DELETE);
#if BIBLIO_FEATURE_LOANS
            mk(0, L"BUTTON", L"Видати",        BS_PUSHBUTTON | WS_TABSTOP, IDC_BTN_ISSUE_LOAN);
            mk(0, L"BUTTON", L"Повернути",     BS_PUSHBUTTON | WS_TABSTOP, IDC_BTN_RETURN_LOAN);
#endif
#if BIBLIO_FEATURE_READER_CARD
            mk(0, L"BUTTON", L"Картка читача", BS_PUSHBUTTON | WS_TABSTOP, IDC_BTN_READER_CARD);
#endif
            mk(0, L"BUTTON", L"Звіт",          BS_PUSHBUTTON | WS_TABSTOP, IDC_BTN_REPORT);
#if BIBLIO_FEATURE_RESERVATIONS
            mk(0, L"BUTTON", L"Заявки",        BS_PUSHBUTTON | WS_TABSTOP, IDC_BTN_RESERVATIONS);
#endif
#if BIBLIO_FEATURE_OVERDUE
            mk(0, L"BUTTON", L"Прострочені",   BS_PUSHBUTTON | WS_TABSTOP, IDC_BTN_OVERDUE);
#endif

            HWND hSearch = mk(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, IDC_EDIT_SEARCH);
            HWND hFilter = mk(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_COMBO_FILTER);
            if (hFilter) {
                SendMessageW(hFilter, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Усі записи"));
                SendMessageW(hFilter, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Активні / 0.00"));
                SendMessageW(hFilter, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Інші / Видано"));
                SendMessageW(hFilter, CB_SETCURSEL, 0, 0);
            }
            mk(0, L"BUTTON", L"Скинути", BS_PUSHBUTTON | WS_TABSTOP, IDC_BTN_APPLY);

#if BIBLIO_VERSION_SWITCHER
            HWND hVer = mk(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_COMBO_VERSION);
            if (hVer) {
                SendMessageW(hVer, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Версія 1.0.0"));
                SendMessageW(hVer, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Версія 2.0.0"));
                SendMessageW(hVer, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Версія 2.0.1"));
                SendMessageW(hVer, CB_SETCURSEL, static_cast<WPARAM>(versionToIndex(kBuildRelease)), 0);
            }
#endif

            HWND hList = mk(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_TABSTOP, IDC_LIST_RECORDS);
            ListView_SetExtendedListViewStyle(hList,
                LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);

            mk(WS_EX_CLIENTEDGE, L"EDIT", L"",
                ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_READONLY, IDC_EDIT_NOTES);

            mk(0, STATUSCLASSNAMEW, L"", SBARS_SIZEGRIP, IDC_STATUS_BAR);

            SetMenu(hWnd, createMainMenu());
            applyUiFont(hWnd);
            if (hSearch) {
                SendMessageW(hSearch, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Пошук у розділі… (Ctrl+F)"));
            }
            layoutMainWindow(hWnd);

#if BIBLIO_FEATURE_MYSQL
            syncFromMySqlIfAvailable(ctx);
            SetTimer(hWnd, kTimerMySqlSyncId, static_cast<UINT>(ctx->mysql_gateway.config().sync_interval_sec) * 1000, nullptr);
#endif
            refreshMainView(hWnd, ctx);
            return 0;
        }
        case WM_SIZE: {
            if (wParam != SIZE_MINIMIZED) {
                layoutMainWindow(hWnd);
            }
            return 0;
        }
        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 900;
            mmi->ptMinTrackSize.y = 460;
            return 0;
        }
        case WM_CONTEXTMENU: {
            HWND hList = GetDlgItem(hWnd, IDC_LIST_RECORDS);
            if (ctx && hList && reinterpret_cast<HWND>(wParam) == hList) {
                POINT pt{ static_cast<int>(static_cast<short>(LOWORD(lParam))),
                          static_cast<int>(static_cast<short>(HIWORD(lParam))) };
                if (pt.x == -1 && pt.y == -1) {
                    const int sel = ListView_GetNextItem(hList, -1, LVNI_SELECTED);
                    RECT r{};
                    if (sel >= 0 && ListView_GetItemRect(hList, sel, &r, LVIR_BOUNDS)) {
                        pt = { r.left + 24, r.bottom };
                    } else {
                        pt = { 0, 0 };
                    }
                    ClientToScreen(hList, &pt);
                } else {
                    POINT cp = pt;
                    ScreenToClient(hList, &cp);
                    LVHITTESTINFO hti{};
                    hti.pt = cp;
                    const int hit = ListView_HitTest(hList, &hti);
                    if (hit >= 0) {
                        ListView_SetItemState(hList, hit, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                    }
                }
                showRecordsContextMenu(hWnd, pt, ctx->current_role);
                return 0;
            }
            break;
        }
        case WM_TIMER: {
            if (ctx && wParam == kTimerMySqlSyncId && ctx->modal_depth == 0) {
                syncFromMySqlIfAvailable(ctx);
                refreshMainView(hWnd, ctx);
                return 0;
            }
            break;
        }
        case WM_NOTIFY: {
            auto* nmhdr = reinterpret_cast<NMHDR*>(lParam);
            if (ctx && nmhdr && nmhdr->idFrom == IDC_TAB_SECTIONS && nmhdr->code == TCN_SELCHANGE) {
                HWND hTab = GetDlgItem(hWnd, IDC_TAB_SECTIONS);
                ctx->active_visible_tab = TabCtrl_GetCurSel(hTab);
                ctx->sort_col = -1;
                refreshMainView(hWnd, ctx);
                return 0;
            }
            if (ctx && nmhdr && nmhdr->idFrom == IDC_LIST_RECORDS) {
                if (nmhdr->code == LVN_COLUMNCLICK) {
                    auto* nmlv = reinterpret_cast<NMLISTVIEW*>(lParam);
                    if (ctx->sort_col == nmlv->iSubItem) {
                        ctx->sort_asc = !ctx->sort_asc;
                    } else {
                        ctx->sort_col = nmlv->iSubItem;
                        ctx->sort_asc = true;
                    }
                    refreshMainView(hWnd, ctx);
                    return 0;
                }
                if (nmhdr->code == NM_DBLCLK) {
                    auto* nmia = reinterpret_cast<NMITEMACTIVATE*>(lParam);
                    if (nmia->iItem >= 0) {
#if BIBLIO_FEATURE_READER_CARD
                        const int cmd = (ctx->current_role == Role::Client) ? IDC_BTN_READER_CARD : IDC_BTN_EDIT;
                        SendMessageW(hWnd, WM_COMMAND, MAKEWPARAM(cmd, BN_CLICKED), 0);
#else
                        if (ctx->current_role != Role::Client) {
                            SendMessageW(hWnd, WM_COMMAND, MAKEWPARAM(IDC_BTN_EDIT, BN_CLICKED), 0);
                        }
#endif
                    }
                    return 0;
                }
            }
            break;
        }
        case WM_COMMAND: {
            if (!ctx) {
                break;
            }
            const int id = LOWORD(wParam);
            const int code = HIWORD(wParam);
            const TabSectionContent* vis_sec = getVisibleSectionAt(ctx->sections, ctx->active_version, ctx->active_visible_tab);
            if (!vis_sec) {
                break;
            }
            TabSectionContent* target_sec = getMutableSectionByName(ctx->sections, vis_sec->tab_name);
            if (!target_sec) {
                break;
            }

            if ((id == IDC_COMBO_VERSION && code == CBN_SELCHANGE) || (id >= IDM_VER_100 && id <= IDM_VER_201)) {
                int sel = 2;
                if (id == IDC_COMBO_VERSION) {
                    HWND hVer = GetDlgItem(hWnd, IDC_COMBO_VERSION);
                    sel = hVer ? static_cast<int>(SendMessageW(hVer, CB_GETCURSEL, 0, 0)) : 2;
                } else {
                    sel = id - IDM_VER_100;
                }
                if (sel == 0) {
                    ctx->active_version = ReleaseVersion::V1_0_0;
                } else if (sel == 1) {
                    ctx->active_version = ReleaseVersion::V2_0_0;
                } else {
                    ctx->active_version = ReleaseVersion::V2_0_1;
                }
                ctx->active_visible_tab = 0;
                ctx->sort_col = -1;
                refreshMainView(hWnd, ctx);
                return 0;
            }
            if (id == IDC_BTN_APPLY) {
                SetWindowTextW(GetDlgItem(hWnd, IDC_EDIT_SEARCH), L"");
                SendDlgItemMessageW(hWnd, IDC_COMBO_FILTER, CB_SETCURSEL, 0, 0);
                refreshMainView(hWnd, ctx);
                return 0;
            }
            if (id == IDC_EDIT_SEARCH && code == EN_CHANGE) {
                refreshMainView(hWnd, ctx);
                return 0;
            }
            if (id == IDC_COMBO_FILTER && code == CBN_SELCHANGE) {
                refreshMainView(hWnd, ctx);
                return 0;
            }
            if (id == IDM_FOCUS_SEARCH) {
                HWND hSearch = GetDlgItem(hWnd, IDC_EDIT_SEARCH);
                SetFocus(hSearch);
                SendMessageW(hSearch, EM_SETSEL, 0, -1);
                return 0;
            }
            if (id == IDM_EXIT) {
                PostMessageW(hWnd, WM_CLOSE, 0, 0);
                return 0;
            }
            if (id == IDC_BTN_SYNC_NOW) {
                syncFromMySqlIfAvailable(ctx);
                refreshMainView(hWnd, ctx);
                std::wstring msg_txt = ctx->mysql_online
                    ? L"Синхронізацію з MySQL виконано."
                    : (L"MySQL недоступний — використано локальні дані.\n\nПричина: " + ctx->mysql_gateway.lastError());
                MessageBoxW(
                    hWnd,
                    msg_txt.c_str(),
                    L"Синхронізація між пристроями",
                    MB_OK | (ctx->mysql_online ? MB_ICONINFORMATION : MB_ICONWARNING)
                );
                return 0;
            }
            if (id == IDC_BTN_MYSQL_CFG) {
                if (ctx->current_role != Role::Administrator) {
                    MessageBoxW(hWnd, L"Налаштування підключення MySQL доступні лише для «адмін».", L"Обмеження ролі", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                db::MySqlConfig cfg = ctx->mysql_gateway.config();
                if (showMySqlConfigDialog(hWnd, cfg)) {
                    ctx->mysql_gateway.setConfig(cfg);
                    db::saveMySqlConfig(cfg);
                    KillTimer(hWnd, kTimerMySqlSyncId);
                    SetTimer(hWnd, kTimerMySqlSyncId, static_cast<UINT>(cfg.sync_interval_sec) * 1000, nullptr);
                    ctx->mysql_gateway.ensureSchema();
                    syncFromMySqlIfAvailable(ctx);
                    refreshMainView(hWnd, ctx);
                }
                return 0;
            }
            if (id == IDC_BTN_HELP) {
                showHelpForm(hWnd, helpTopicForSection(target_sec->tab_name));
                return 0;
            }
            if (id == IDC_BTN_ABOUT) {
                showAboutForm(hWnd, ctx->active_version);
                return 0;
            }
            if (id == IDC_BTN_RELOGIN) {
                const auto choices = buildLoginChoices(ctx->sections);
                AuthResult auth{};
                if (showLoginDialog(hWnd, auth, choices, ctx->current_user, &ctx->credentials) && auth.authenticated) {
                    ctx->current_user = auth.username;
                    ctx->current_role = auth.role;
                    refreshMainView(hWnd, ctx);
                }
                return 0;
            }
            if (id == IDC_BTN_ADMIN) {
                const auto choices = buildLoginChoices(ctx->sections);
                AuthResult auth{};
                if (showLoginDialog(hWnd, auth, choices, L"адмін", &ctx->credentials) && auth.authenticated) {
                    ctx->current_user = auth.username;
                    ctx->current_role = auth.role;
                    refreshMainView(hWnd, ctx);
                    if (ctx->current_role == Role::Administrator) {
                        showAdminDialog(hWnd, ctx->current_user);
                    } else {
                        MessageBoxW(
                            hWnd,
                            L"Вхід виконано з роллю Client. Розділ адміністрування доступний лише для «адмін».",
                            L"Рівень доступу",
                            MB_OK | MB_ICONINFORMATION
                        );
                    }
                }
                return 0;
            }
            if (id == IDC_BTN_CHANGE_PASSWORD) {
                if (ctx->current_role != Role::Client) {
                    MessageBoxW(hWnd, L"Змінити можна лише пароль читача. Пароль адміністратора змінити тут не можна.",
                        L"Зміна пароля", MB_OK | MB_ICONINFORMATION);
                    return 0;
                }
                const std::wstring reader = ctx->current_user;
                std::wstring old_pw;
                std::wstring new_pw;
                bool accepted = false;
                {
                    ModalGuard guard(ctx);
                    accepted = showPasswordDialog(hWnd, L"Зміна пароля", L"Читач: " + reader +
                        L"\nНовий пароль — щонайменше 4 символи.", true, L"", old_pw, new_pw);
                }
                if (!accepted) {
                    return 0;
                }
                const auto verified = ctx->credentials.verifyReader(reader, old_pw);
                if (verified == CredentialService::VerifyResult::NoConnection) {
                    MessageBoxW(hWnd, (L"Немає зв'язку з MySQL.\n\n" + ctx->credentials.lastError()).c_str(), L"Зміна пароля", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                if (verified != CredentialService::VerifyResult::Ok) {
                    MessageBoxW(hWnd, L"Поточний пароль невірний.", L"Зміна пароля", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                if (!ctx->credentials.setReaderPassword(reader, new_pw)) {
                    MessageBoxW(hWnd, ctx->credentials.lastError().c_str(), L"Зміна пароля", MB_OK | MB_ICONWARNING);
                    return 0;
                }
#if BIBLIO_FEATURE_AUDIT
                appendAuditEvent(ctx, L"Зміна пароля читача: " + reader, L"OK");
#endif
                MessageBoxW(hWnd, L"Пароль змінено. Використовуйте його при наступному вході.", L"Зміна пароля", MB_OK | MB_ICONINFORMATION);
                return 0;
            }

            if (id == IDC_BTN_RESET_PASSWORD) {
                if (ctx->current_role != Role::Administrator) {
                    MessageBoxW(hWnd, L"Скидання пароля читача доступне лише адміністратору.", L"Обмеження ролі", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                HWND hList = GetDlgItem(hWnd, IDC_LIST_RECORDS);
                const int sel_row = findSelectedRowIndex(hList, *target_sec);
                if (target_sec->tab_name != L"Читачі" || sel_row < 0 || sel_row >= static_cast<int>(target_sec->rows.size())) {
                    MessageBoxW(hWnd, L"Відкрийте розділ «Читачі» та виділіть читача, якому треба задати новий пароль.",
                        L"Скидання пароля", MB_OK | MB_ICONINFORMATION);
                    return 0;
                }
                const std::wstring reader = target_sec->rows[static_cast<size_t>(sel_row)].field1;
                std::wstring unused_old;
                std::wstring new_pw;
                bool accepted = false;
                {
                    ModalGuard guard(ctx);
                    accepted = showPasswordDialog(hWnd, L"Новий пароль читача", L"Читач: " + reader +
                        L"\nЗа замовчуванням пропонується початковий пароль 1234.", false, auth::kDefaultReaderPassword, unused_old, new_pw);
                }
                if (!accepted) {
                    return 0;
                }
                if (!ctx->credentials.setReaderPassword(reader, new_pw)) {
                    MessageBoxW(hWnd, ctx->credentials.lastError().c_str(), L"Скидання пароля", MB_OK | MB_ICONWARNING);
                    return 0;
                }
#if BIBLIO_FEATURE_AUDIT
                appendAuditEvent(ctx, L"Скидання пароля читача: " + reader, L"OK");
#endif
                MessageBoxW(hWnd, (L"Новий пароль для «" + reader + L"» збережено.").c_str(), L"Скидання пароля", MB_OK | MB_ICONINFORMATION);
                return 0;
            }

            if (id == IDC_BTN_ISSUE_LOAN) {
                if (ctx->current_role == Role::Client) {
                    MessageBoxW(hWnd, L"Видача книг та дисків виконується оператором / адміністратором.", L"Обмеження ролі", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                if (!isLoanableSectionName(target_sec->tab_name)) {
                    MessageBoxW(hWnd, L"Видача доступна у розділах «Книги» та «CD/Відео/Аудіо».", L"Видача читачу", MB_OK | MB_ICONINFORMATION);
                    return 0;
                }
                HWND hList = GetDlgItem(hWnd, IDC_LIST_RECORDS);
                const int sel_row = findSelectedRowIndex(hList, *target_sec);
                if (sel_row < 0 || sel_row >= static_cast<int>(target_sec->rows.size())) {
                    MessageBoxW(hWnd, L"Оберіть книгу або диск у таблиці для видачі.", L"Видача читачу", MB_OK | MB_ICONINFORMATION);
                    return 0;
                }
                if (!ctx->mysql_online) {
                    MessageBoxW(hWnd, L"Видача оформлюється лише за наявності підключення до MySQL: дані спільні для всіх екземплярів програми.\n\nПеревірте Файл → Налаштування MySQL.", L"Немає підключення до MySQL", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                // Копії: під час модального діалогу таймерна синхронізація може замінити рядки розділу.
                const TabRowData item_copy = target_sec->rows[static_cast<size_t>(sel_row)];
                const std::wstring section_name = target_sec->tab_name;
                if (extractLeadingQuantity(item_copy.field4) <= 0) {
                    MessageBoxW(hWnd, L"Немає вільних примірників для видачі.", L"Відмова у видачі", MB_OK | MB_ICONWARNING);
                    return 0;
                }

                std::vector<std::wstring> reader_names;
                const auto all_choices = buildLoginChoices(ctx->sections);
                for (const auto& ch : all_choices) {
                    if (ch != L"адмін" && ch != L"користувач") {
                        reader_names.push_back(ch);
                    }
                }
                if (reader_names.empty()) {
                    reader_names.push_back(L"Коваленко Олена Сергіївна");
                }

                LoanDialogPayload loan_payload{};
                bool dialog_ok = false;
                {
                    ModalGuard guard(ctx);
                    dialog_ok = showLoanDialog(hWnd, item_copy, reader_names, reader_names.front(), loan_payload) && loan_payload.confirmed;
                }
                if (dialog_ok) {
                    const auto outcome = ctx->mysql_gateway.issueItem(
                        section_name, item_copy.field1, loan_payload.reader_name, loan_payload.days_count, ctx->current_user);
                    if (outcome.result == db::LoanOpResult::Ok) {
                        appendAuditEvent(ctx, L"Видача (" + section_name + L"): " + item_copy.field1 + L" -> " + loan_payload.reader_name,
                            L"До " + outcome.due_date);
                        syncFromMySqlIfAvailable(ctx);
                        refreshMainView(hWnd, ctx);
                        MessageBoxW(
                            hWnd,
                            (L"Видано «" + item_copy.field1 + L"» читачу «" + loan_payload.reader_name + L"» до " + outcome.due_date + L".").c_str(),
                            L"Видачу оформлено",
                            MB_OK | MB_ICONINFORMATION
                        );
                    } else {
                        MessageBoxW(hWnd, describeLoanOpFailure(outcome, ctx->mysql_gateway).c_str(), L"Видачу не оформлено", MB_OK | MB_ICONWARNING);
                        syncFromMySqlIfAvailable(ctx);
                        refreshMainView(hWnd, ctx);
                    }
                }
                return 0;
            }

            if (id == IDC_BTN_RETURN_LOAN) {
                if (ctx->current_role == Role::Client) {
                    MessageBoxW(hWnd, L"Повернення книг та дисків виконується оператором / адміністратором.", L"Обмеження ролі", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                if (!isLoanableSectionName(target_sec->tab_name)) {
                    MessageBoxW(hWnd, L"Повернення доступне у розділах «Книги» та «CD/Відео/Аудіо».", L"Повернення до фонду", MB_OK | MB_ICONINFORMATION);
                    return 0;
                }
                HWND hList = GetDlgItem(hWnd, IDC_LIST_RECORDS);
                const int sel_row = findSelectedRowIndex(hList, *target_sec);
                if (sel_row < 0 || sel_row >= static_cast<int>(target_sec->rows.size())) {
                    MessageBoxW(hWnd, L"Оберіть книгу або диск у таблиці для оформлення повернення.", L"Повернення до фонду", MB_OK | MB_ICONINFORMATION);
                    return 0;
                }
                if (!ctx->mysql_online) {
                    MessageBoxW(hWnd, L"Повернення оформлюється лише за наявності підключення до MySQL.", L"Немає підключення до MySQL", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                const std::wstring item_title = target_sec->rows[static_cast<size_t>(sel_row)].field1;
                const std::wstring section_name = target_sec->tab_name;

                std::vector<db::RemoteLoan> loans;
                if (!ctx->mysql_gateway.fetchActiveLoans(loans)) {
                    MessageBoxW(hWnd, (L"Не вдалося отримати видачі з MySQL.\n\n" + ctx->mysql_gateway.lastError()).c_str(), L"Повернення до фонду", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                std::vector<db::RemoteLoan> matches;
                for (const auto& l : loans) {
                    if (l.item_title == item_title) {
                        matches.push_back(l);
                    }
                }
                if (matches.empty()) {
                    MessageBoxW(hWnd, (L"Для «" + item_title + L"» немає активних видач.").c_str(), L"Повернення до фонду", MB_OK | MB_ICONINFORMATION);
                    return 0;
                }
                if (matches.size() > 1) {
                    MessageBoxW(hWnd,
                        L"Цю позицію взяло кілька читачів. У наступному вікні оберіть читача й натисніть «Прийняти повернення».",
                        L"Повернення до фонду", MB_OK | MB_ICONINFORMATION);
                    std::vector<DialogAuditEntry> log;
                    {
                        ModalGuard guard(ctx);
                        showOverdueLoansDialog(hWnd, ctx->mysql_gateway, ctx->current_user, true, item_title, false, log);
                    }
                    for (const auto& e : log) {
                        appendAuditEvent(ctx, e.event, e.result);
                    }
                    syncFromMySqlIfAvailable(ctx);
                    refreshMainView(hWnd, ctx);
                    return 0;
                }

                const auto outcome = ctx->mysql_gateway.returnItem(matches[0].item_type, item_title, matches[0].reader_name, ctx->current_user);
                if (outcome.result == db::LoanOpResult::Ok) {
                    appendAuditEvent(ctx, L"Повернення (" + section_name + L"): " + item_title + L" <- " + matches[0].reader_name,
                        matches[0].days_overdue > 0 ? L"Повернено, прострочено " + std::to_wstring(matches[0].days_overdue) + L" дн." : L"Повернено");
                    syncFromMySqlIfAvailable(ctx);
                    refreshMainView(hWnd, ctx);
                    MessageBoxW(hWnd, (L"Повернення «" + item_title + L"» від «" + matches[0].reader_name + L"» оформлено.").c_str(),
                        L"Повернення оформлено", MB_OK | MB_ICONINFORMATION);
                } else {
                    MessageBoxW(hWnd, describeLoanOpFailure(outcome, ctx->mysql_gateway).c_str(), L"Повернення не оформлено", MB_OK | MB_ICONWARNING);
                    syncFromMySqlIfAvailable(ctx);
                    refreshMainView(hWnd, ctx);
                }
                return 0;
            }

            if (id == IDC_BTN_READER_CARD) {
                if (!ctx->mysql_online) {
                    MessageBoxW(hWnd, L"Картка читача, бронювання та видача працюють лише за наявності підключення до MySQL: дані спільні для всіх екземплярів програми.\n\nПеревірте Файл → Налаштування MySQL.", L"Немає підключення до MySQL", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                std::wstring target_reader = ctx->current_user;
                const bool is_staff = (ctx->current_role == Role::Administrator || ctx->current_role == Role::Librarian);
                if (is_staff) {
                    HWND hList = GetDlgItem(hWnd, IDC_LIST_RECORDS);
                    const int sel_row = findSelectedRowIndex(hList, *target_sec);
                    TabSectionContent* readers_sec = getMutableSectionByName(ctx->sections, L"Читачі");
                    if (target_sec->tab_name == L"Читачі" && sel_row >= 0 && sel_row < static_cast<int>(target_sec->rows.size())) {
                        target_reader = target_sec->rows[static_cast<size_t>(sel_row)].field1;
                    } else if (readers_sec && !readers_sec->rows.empty()) {
                        target_reader = readers_sec->rows.front().field1;
                        MessageBoxW(hWnd, (L"Читача не обрано у розділі «Читачі». Відкрито картку: " + target_reader + L".").c_str(),
                            L"Картка читача", MB_OK | MB_ICONINFORMATION);
                    }
                }

                std::vector<CatalogEntry> catalog;
                for (const auto& sec : ctx->sections) {
                    if (!isLoanableSectionName(sec.tab_name)) {
                        continue;
                    }
                    for (const auto& r : sec.rows) {
                        catalog.push_back(CatalogEntry{ sec.tab_name, r.field1, extractLeadingQuantity(r.field4) });
                    }
                }

                ReaderCardDialogState card_state{};
                {
                    ModalGuard guard(ctx);
                    showReaderCardDialog(hWnd, ctx->mysql_gateway, target_reader, ctx->current_user, is_staff, catalog, card_state);
                }
                if (card_state.modified) {
                    for (const auto& e : card_state.log) {
                        appendAuditEvent(ctx, L"Картка читача (" + target_reader + L"): " + e.event, e.result);
                    }
                    syncFromMySqlIfAvailable(ctx);
                    refreshMainView(hWnd, ctx);
                }
                return 0;
            }

            if (id == IDC_BTN_RESERVATIONS || id == IDC_BTN_OVERDUE) {
                if (ctx->current_role == Role::Client) {
                    MessageBoxW(hWnd, L"Ця функція доступна оператору / адміністратору.", L"Обмеження ролі", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                if (!ctx->mysql_online) {
                    MessageBoxW(hWnd, L"Потрібне підключення до MySQL: заявки та видачі зберігаються у спільній базі.", L"Немає підключення до MySQL", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                std::vector<DialogAuditEntry> log;
                {
                    ModalGuard guard(ctx);
                    if (id == IDC_BTN_RESERVATIONS) {
                        showReservationsDialog(hWnd, ctx->mysql_gateway, ctx->current_user, log);
                    } else {
                        showOverdueLoansDialog(hWnd, ctx->mysql_gateway, ctx->current_user, true, L"", true, log);
                    }
                }
                for (const auto& e : log) {
                    appendAuditEvent(ctx, e.event, e.result);
                }
                syncFromMySqlIfAvailable(ctx);
                refreshMainView(hWnd, ctx);
                return 0;
            }

            if (id == IDC_BTN_REPORT) {
                showReportDialog(hWnd, *target_sec, ctx->active_version);
                return 0;
            }
            if (id == IDC_BTN_ADD || id == IDC_BTN_EDIT) {
                if (ctx->current_role == Role::Client) {
                    MessageBoxW(hWnd, L"Обраний читач (Client) працює у режимі перегляду та пошуку.", L"Обмеження ролі", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                const TabRowData* seed = nullptr;
                int sel_row = -1;
                if (id == IDC_BTN_EDIT) {
                    HWND hList = GetDlgItem(hWnd, IDC_LIST_RECORDS);
                    sel_row = findSelectedRowIndex(hList, *target_sec);
                    if (sel_row >= 0 && sel_row < static_cast<int>(target_sec->rows.size())) {
                        seed = &target_sec->rows[static_cast<size_t>(sel_row)];
                    }
                }

                RecordDialogPayload payload{};
                if (showRecordOrServiceDialog(hWnd, *target_sec, id == IDC_BTN_EDIT, seed, payload) && payload.saved) {
                    int row_id = (id == IDC_BTN_EDIT && seed) ? seed->id : ctx->next_id++;
                    TabRowData new_row{
                        row_id,
                        payload.field1,
                        payload.field2,
                        payload.field3,
                        payload.field4,
                        payload.field5
                    };

                    db::RemoteRowRecord remote_rec{};
                    remote_rec.id = (id == IDC_BTN_EDIT && seed) ? seed->id : 0;
                    remote_rec.section_name = target_sec->tab_name;
                    remote_rec.field1 = new_row.field1;
                    remote_rec.field2 = new_row.field2;
                    remote_rec.field3 = new_row.field3;
                    remote_rec.field4 = new_row.field4;
                    remote_rec.field5 = new_row.field5;
                    remote_rec.updated_by = ctx->current_user;

                    int assigned_id = row_id;
                    if (ctx->mysql_gateway.upsertRecord(remote_rec, &assigned_id)) {
                        new_row.id = assigned_id;
                        ctx->mysql_online = true;
                        if (target_sec->tab_name == L"Читачі") {
                            ctx->mysql_gateway.upsertReader(new_row.field1, new_row.field2, new_row.field3);
                        }
                    }

                    if (id == IDC_BTN_ADD && target_sec->tab_name == L"Читачі" && !payload.password.empty()) {
                        if (!ctx->credentials.setReaderPassword(new_row.field1, payload.password)) {
                            MessageBoxW(hWnd,
                                (L"Читача додано, але пароль не збережено:\n" + ctx->credentials.lastError() +
                                 L"\n\nЗадайте пароль пізніше: Записи → Скинути пароль читача.").c_str(),
                                L"Пароль читача", MB_OK | MB_ICONWARNING);
                        }
                    }

                    if (id == IDC_BTN_EDIT && sel_row >= 0 && sel_row < static_cast<int>(target_sec->rows.size())) {
                        target_sec->rows[static_cast<size_t>(sel_row)] = new_row;
                    } else {
                        target_sec->rows.push_back(new_row);
                    }
                    refreshMainView(hWnd, ctx);
                }
                return 0;
            }
            if (id == IDC_BTN_DELETE) {
                if (ctx->current_role != Role::Administrator) {
                    MessageBoxW(hWnd, L"Видалення записів доступне лише для «адмін» (Administrator).", L"Обмеження ролі", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                HWND hList = GetDlgItem(hWnd, IDC_LIST_RECORDS);
                int sel_row = findSelectedRowIndex(hList, *target_sec);
                if (sel_row >= 0 && sel_row < static_cast<int>(target_sec->rows.size())) {
                    const int del_id = target_sec->rows[static_cast<size_t>(sel_row)].id;
                    ctx->mysql_gateway.deleteRecord(del_id, target_sec->tab_name);
                    target_sec->rows.erase(target_sec->rows.begin() + sel_row);
                    refreshMainView(hWnd, ctx);
                } else {
                    MessageBoxW(hWnd, L"Оберіть рядок у таблиці для видалення.", L"Видалення запису", MB_OK | MB_ICONINFORMATION);
                }
                return 0;
            }
            break;
        }
        case WM_DESTROY:
            KillTimer(hWnd, kTimerMySqlSyncId);
            if (ctx) {
                delete ctx;
                SetWindowLongPtrW(hWnd, GWLP_USERDATA, 0);
            }
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

} // namespace biblioservice::forms

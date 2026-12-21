#include "ui_forms.hpp"
#include <windows.h>
#include <algorithm>
#include <vector>

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    using namespace biblioservice::forms;

    const auto initial_sections = buildTabSections();
    auto login_choices = buildLoginChoices(initial_sections);

    // Паролі читачів: у випусках 2.x перевіряються за базою MySQL (налаштування беруться з %APPDATA%),
    // у випуску 1.0.0 — за локальним сховищем.
    CredentialService credentials;
#if BIBLIO_FEATURE_MYSQL
    biblioservice::db::MySqlSyncGateway startup_gateway(biblioservice::db::loadMySqlConfig());
    credentials.bindGateway(&startup_gateway);

    // Читачі, додані на інших комп'ютерах, мають бути у списку входу
    std::vector<biblioservice::db::RemoteReaderEntry> remote_readers;
    if (startup_gateway.fetchReaders(remote_readers)) {
        for (const auto& r : remote_readers) {
            if (!r.full_name.empty() &&
                std::find(login_choices.begin(), login_choices.end(), r.full_name) == login_choices.end()) {
                login_choices.push_back(r.full_name);
            }
        }
    }
#endif

    AuthResult startup_auth{};
    if (!showLoginDialog(nullptr, startup_auth, login_choices, L"", &credentials)) {
        return 0;
    }

    const wchar_t* kClassName = L"BiblioServiceMainFormClass";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MainFormProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hIconSm = wc.hIcon;
    wc.lpszClassName = kClassName;

    RegisterClassExW(&wc);

    HWND hMain = CreateWindowExW(
        0,
        kClassName,
        APP_WINDOW_TITLE,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 1100, 680,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hMain) {
        return 0;
    }

    auto* ctx = reinterpret_cast<MainWindowContext*>(GetWindowLongPtrW(hMain, GWLP_USERDATA));
    if (ctx) {
        ctx->current_user = startup_auth.username;
        ctx->current_role = startup_auth.role;
        refreshMainView(hMain, ctx);
    }

    ShowWindow(hMain, nCmdShow);
    UpdateWindow(hMain);

    HACCEL hAccel = createMainAccelerators();

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (hAccel && TranslateAcceleratorW(hMain, hAccel, &msg)) {
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (hAccel) {
        DestroyAcceleratorTable(hAccel);
    }

    return static_cast<int>(msg.wParam);
}

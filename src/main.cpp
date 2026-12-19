#include "ui_forms.hpp"
#include <windows.h>

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    using namespace biblioservice::forms;

    const auto initial_sections = buildTabSections();
    const auto login_choices = buildLoginChoices(initial_sections);

    AuthResult startup_auth{};
    if (!showLoginDialog(nullptr, startup_auth, login_choices, L"")) {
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

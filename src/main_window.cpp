#include "main_window.h"
#include "utils.h"
#include <windowsx.h>
#include <commctrl.h>
#include <algorithm>

// Window class name
static const wchar_t* WINDOW_CLASS_NAME = L"SecureMessengerWindow";

MainWindow::MainWindow() 
    : m_hwnd(nullptr)
    , m_hInstance(GetModuleHandle(nullptr))
    , m_crypto(std::make_unique<CryptoEngine>())
    , m_scrollPos(0)
    , m_contentHeight(800)  // Initial content height estimation
{
    // Initialize all control handles to nullptr
    m_hEditMyPubkey = nullptr;
    m_hButtonCopyPubkey = nullptr;
    m_hEditPeerPubkey = nullptr;
    m_hButtonSetPeerKey = nullptr;
    m_hEditFingerprint = nullptr;
    m_hEditPlaintext = nullptr;
    m_hButtonEncrypt = nullptr;
    m_hEditCiphertextOut = nullptr;
    m_hButtonCopyCipher = nullptr;
    m_hEditCiphertextIn = nullptr;
    m_hButtonDecrypt = nullptr;
    m_hEditPlaintextOut = nullptr;
    m_hButtonNewKeypair = nullptr;
    m_hStaticStatus = nullptr;
}

MainWindow::~MainWindow() {
    if (m_hwnd) {
        DestroyWindow(m_hwnd);
    }
}

bool MainWindow::create() {
    // Register window class
    WNDCLASSEX wcex = {};
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WindowProc;
    wcex.hInstance = m_hInstance;
    wcex.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszClassName = WINDOW_CLASS_NAME;
    wcex.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);

    if (!RegisterClassEx(&wcex)) {
        return false;
    }

    // Create window
    m_hwnd = CreateWindowEx(
        0,
        WINDOW_CLASS_NAME,
        L"Secure Messenger - X25519 + ChaCha20-Poly1305",
        WS_OVERLAPPEDWINDOW | WS_VSCROLL,  // Add vertical scroll bar
        CW_USEDEFAULT, CW_USEDEFAULT,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        nullptr,
        nullptr,
        m_hInstance,
        this
    );

    if (!m_hwnd) {
        return false;
    }

    // Generate initial keypair
    if (!m_crypto->generate_keypair()) {
        show_error("Failed to generate initial keypair");
        return false;
    }

    return true;
}

void MainWindow::show() {
    if (m_hwnd) {
        ShowWindow(m_hwnd, SW_SHOWNORMAL);
        UpdateWindow(m_hwnd);
    }
}

void MainWindow::message_loop() {
    MSG msg = {};
    
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

LRESULT CALLBACK MainWindow::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    MainWindow* pThis = nullptr;

    if (uMsg == WM_NCCREATE) {
        CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
        pThis = reinterpret_cast<MainWindow*>(pCreate->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
        pThis->m_hwnd = hwnd;
    } else {
        pThis = reinterpret_cast<MainWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }

    if (pThis) {
        switch (uMsg) {
        case WM_CREATE:
            return pThis->handle_create();
        case WM_COMMAND:
            return pThis->handle_command(wParam, lParam);
        case WM_DESTROY:
            return pThis->handle_destroy();
        case WM_VSCROLL:
            return pThis->handle_vscroll(wParam, lParam);
        case WM_MOUSEWHEEL:
            return pThis->handle_mousewheel(wParam, lParam);
        case WM_SIZE:
            return pThis->handle_size(wParam, lParam);
        }
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

LRESULT MainWindow::handle_create() {
    // Initialize common controls
    InitCommonControls();

    int yPos = 10 - m_scrollPos;  // Adjust for scroll position
    const int margin = 10;
    const int buttonWidth = 100;
    const int editHeight = 25;
    const int buttonHeight = 30;

    // Key Exchange Section
    CreateWindow(L"STATIC", L"Key Exchange", WS_VISIBLE | WS_CHILD | SS_LEFT,
                10, yPos, 300, 20, m_hwnd, nullptr, m_hInstance, nullptr);
    yPos += 30;

    // My Public Key
    CreateWindow(L"STATIC", L"My Public Key:", WS_VISIBLE | WS_CHILD | SS_LEFT,
                10, yPos, 200, 20, m_hwnd, nullptr, m_hInstance, nullptr);
    yPos += 25;

    m_hEditMyPubkey = CreateWindow(L"EDIT", L"", 
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_READONLY | ES_MULTILINE | ES_AUTOHSCROLL,
                10, yPos, 600, 60, m_hwnd, (HMENU)ID_EDIT_MY_PUBKEY, m_hInstance, nullptr);
    
    m_hButtonCopyPubkey = CreateWindow(L"BUTTON", L"Copy", 
                WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
                620, yPos, buttonWidth, 30, m_hwnd, (HMENU)ID_BUTTON_COPY_PUBKEY, m_hInstance, nullptr);
    yPos += 80;

    // Peer Public Key
    CreateWindow(L"STATIC", L"Peer Public Key:", WS_VISIBLE | WS_CHILD | SS_LEFT,
                10, yPos, 200, 20, m_hwnd, nullptr, m_hInstance, nullptr);
    yPos += 25;

    m_hEditPeerPubkey = CreateWindow(L"EDIT", L"", 
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_MULTILINE | ES_AUTOHSCROLL,
                10, yPos, 600, 60, m_hwnd, (HMENU)ID_EDIT_PEER_PUBKEY, m_hInstance, nullptr);
    
    m_hButtonSetPeerKey = CreateWindow(L"BUTTON", L"Set", 
                WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
                620, yPos, buttonWidth, 30, m_hwnd, (HMENU)ID_BUTTON_SET_PEER_KEY, m_hInstance, nullptr);
    yPos += 80;

    // Shared Key Fingerprint
    CreateWindow(L"STATIC", L"Shared Key Fingerprint:", WS_VISIBLE | WS_CHILD | SS_LEFT,
                10, yPos, 300, 20, m_hwnd, nullptr, m_hInstance, nullptr);
    yPos += 25;

    m_hEditFingerprint = CreateWindow(L"EDIT", L"", 
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_READONLY | ES_CENTER,
                10, yPos, 300, editHeight, m_hwnd, (HMENU)ID_EDIT_FINGERPRINT, m_hInstance, nullptr);

    m_hButtonNewKeypair = CreateWindow(L"BUTTON", L"New Keypair", 
                WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
                320, yPos, 120, buttonHeight, m_hwnd, (HMENU)ID_BUTTON_NEW_KEYPAIR, m_hInstance, nullptr);
    yPos += 50;

    // Encryption Section
    CreateWindow(L"STATIC", L"Message Encryption", WS_VISIBLE | WS_CHILD | SS_LEFT,
                10, yPos, 300, 20, m_hwnd, nullptr, m_hInstance, nullptr);
    yPos += 30;

    CreateWindow(L"STATIC", L"Plaintext:", WS_VISIBLE | WS_CHILD | SS_LEFT,
                10, yPos, 200, 20, m_hwnd, nullptr, m_hInstance, nullptr);
    yPos += 25;

    m_hEditPlaintext = CreateWindow(L"EDIT", L"", 
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL,
                10, yPos, 600, 80, m_hwnd, (HMENU)ID_EDIT_PLAINTEXT, m_hInstance, nullptr);
    
    m_hButtonEncrypt = CreateWindow(L"BUTTON", L"Encrypt", 
                WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
                620, yPos, buttonWidth, 30, m_hwnd, (HMENU)ID_BUTTON_ENCRYPT, m_hInstance, nullptr);
    yPos += 90;

    CreateWindow(L"STATIC", L"Ciphertext Output:", WS_VISIBLE | WS_CHILD | SS_LEFT,
                10, yPos, 200, 20, m_hwnd, nullptr, m_hInstance, nullptr);
    yPos += 25;

    m_hEditCiphertextOut = CreateWindow(L"EDIT", L"", 
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_READONLY | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL,
                10, yPos, 600, 80, m_hwnd, (HMENU)ID_EDIT_CIPHERTEXT_OUT, m_hInstance, nullptr);
    
    m_hButtonCopyCipher = CreateWindow(L"BUTTON", L"Copy", 
                WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
                620, yPos, buttonWidth, 30, m_hwnd, (HMENU)ID_BUTTON_COPY_CIPHER, m_hInstance, nullptr);
    yPos += 90;

    // Decryption Section
    CreateWindow(L"STATIC", L"Message Decryption", WS_VISIBLE | WS_CHILD | SS_LEFT,
                10, yPos, 300, 20, m_hwnd, nullptr, m_hInstance, nullptr);
    yPos += 30;

    CreateWindow(L"STATIC", L"Ciphertext Input:", WS_VISIBLE | WS_CHILD | SS_LEFT,
                10, yPos, 200, 20, m_hwnd, nullptr, m_hInstance, nullptr);
    yPos += 25;

    m_hEditCiphertextIn = CreateWindow(L"EDIT", L"", 
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL,
                10, yPos, 600, 80, m_hwnd, (HMENU)ID_EDIT_CIPHERTEXT_IN, m_hInstance, nullptr);
    
    m_hButtonDecrypt = CreateWindow(L"BUTTON", L"Decrypt", 
                WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
                620, yPos, buttonWidth, 30, m_hwnd, (HMENU)ID_BUTTON_DECRYPT, m_hInstance, nullptr);
    yPos += 90;

    CreateWindow(L"STATIC", L"Plaintext Output:", WS_VISIBLE | WS_CHILD | SS_LEFT,
                10, yPos, 200, 20, m_hwnd, nullptr, m_hInstance, nullptr);
    yPos += 25;

    m_hEditPlaintextOut = CreateWindow(L"EDIT", L"", 
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_READONLY | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL,
                10, yPos, 710, 80, m_hwnd, (HMENU)ID_EDIT_PLAINTEXT_OUT, m_hInstance, nullptr);
    yPos += 90;

    // Calculate total content height (excluding status bar)
    m_contentHeight = yPos + 10;
    
    // Status bar will be created in handle_size to position it at bottom
    m_hStaticStatus = nullptr;
    
    // Setup scroll info
    update_scroll_info();

    // Update UI with initial state
    update_ui();

    return 0;
}

LRESULT MainWindow::handle_command(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);

    switch (LOWORD(wParam)) {
    case ID_BUTTON_COPY_PUBKEY:
        on_copy_pubkey();
        break;
    case ID_BUTTON_SET_PEER_KEY:
        on_set_peer_key();
        break;
    case ID_BUTTON_ENCRYPT:
        on_encrypt();
        break;
    case ID_BUTTON_COPY_CIPHER:
        on_copy_cipher();
        break;
    case ID_BUTTON_DECRYPT:
        on_decrypt();
        break;
    case ID_BUTTON_NEW_KEYPAIR:
        on_new_keypair();
        break;
    }

    return 0;
}

LRESULT MainWindow::handle_destroy() {
    PostQuitMessage(0);
    return 0;
}

LRESULT MainWindow::handle_vscroll(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    
    int delta = 0;
    switch (LOWORD(wParam)) {
    case SB_LINEUP:
        delta = -SCROLL_LINE_HEIGHT;
        break;
    case SB_LINEDOWN:
        delta = SCROLL_LINE_HEIGHT;
        break;
    case SB_PAGEUP:
        delta = -WINDOW_HEIGHT / 2;
        break;
    case SB_PAGEDOWN:
        delta = WINDOW_HEIGHT / 2;
        break;
    case SB_THUMBTRACK:
    case SB_THUMBPOSITION:
        {
            SCROLLINFO si = {};
            si.cbSize = sizeof(si);
            si.fMask = SIF_TRACKPOS;
            GetScrollInfo(m_hwnd, SB_VERT, &si);
            delta = si.nTrackPos - m_scrollPos;
        }
        break;
    }
    
    if (delta != 0) {
        scroll_window(delta);
    }
    
    return 0;
}

LRESULT MainWindow::handle_mousewheel(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    
    int delta = GET_WHEEL_DELTA_WPARAM(wParam);
    int scrollDelta = -(delta / WHEEL_DELTA) * SCROLL_LINE_HEIGHT * 3; // 3 lines per wheel click
    
    scroll_window(scrollDelta);
    return 0;
}

LRESULT MainWindow::handle_size(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    
    int width = LOWORD(lParam);
    int height = HIWORD(lParam);
    
    // Create or reposition status bar at bottom
    const int statusHeight = 25;
    if (!m_hStaticStatus) {
        m_hStaticStatus = CreateWindow(L"STATIC", L"Ready", 
                    WS_VISIBLE | WS_CHILD | SS_LEFT | SS_SUNKEN,
                    0, height - statusHeight, width, statusHeight, 
                    m_hwnd, (HMENU)ID_STATIC_STATUS, m_hInstance, nullptr);
    } else {
        SetWindowPos(m_hStaticStatus, nullptr, 0, height - statusHeight, 
                     width, statusHeight, SWP_NOZORDER);
    }
    
    update_scroll_info();
    return 0;
}

void MainWindow::on_copy_pubkey() {
    std::string pubkey = m_crypto->get_public_key_base64();
    if (!pubkey.empty()) {
        copy_to_clipboard(pubkey);
        show_status("Public key copied to clipboard");
    }
}

void MainWindow::on_set_peer_key() {
    std::string peer_key = get_window_text(m_hEditPeerPubkey);
    if (peer_key.empty()) {
        show_error("Please enter peer public key");
        return;
    }

    if (!m_crypto->set_peer_public_key(peer_key)) {
        show_error(m_crypto->get_last_error());
        return;
    }

    if (!m_crypto->compute_shared_keys()) {
        show_error(m_crypto->get_last_error());
        return;
    }

    update_fingerprint();
    show_status("Key exchange completed successfully");
}

void MainWindow::on_encrypt() {
    if (!m_crypto->is_session_established()) {
        show_error("Please complete key exchange first");
        return;
    }

    std::string plaintext = get_window_text(m_hEditPlaintext);
    if (plaintext.empty()) {
        show_error("Please enter plaintext to encrypt");
        return;
    }

    std::string ciphertext = m_crypto->encrypt_message(plaintext);
    if (ciphertext.empty()) {
        show_error(m_crypto->get_last_error());
        return;
    }

    set_window_text(m_hEditCiphertextOut, ciphertext);
    show_status("Message encrypted successfully");
}

void MainWindow::on_copy_cipher() {
    std::string ciphertext = get_window_text(m_hEditCiphertextOut);
    if (!ciphertext.empty()) {
        copy_to_clipboard(ciphertext);
        show_status("Ciphertext copied to clipboard");
    }
}

void MainWindow::on_decrypt() {
    if (!m_crypto->is_session_established()) {
        show_error("Please complete key exchange first");
        return;
    }

    std::string ciphertext = get_window_text(m_hEditCiphertextIn);
    if (ciphertext.empty()) {
        show_error("Please enter ciphertext to decrypt");
        return;
    }

    std::string plaintext = m_crypto->decrypt_message(ciphertext);
    if (plaintext.empty()) {
        show_error(m_crypto->get_last_error());
        return;
    }

    set_window_text(m_hEditPlaintextOut, plaintext);
    show_status("Message decrypted successfully");
}

void MainWindow::on_new_keypair() {
    if (!m_crypto->generate_keypair()) {
        show_error(m_crypto->get_last_error());
        return;
    }

    // Clear peer key and reset session
    set_window_text(m_hEditPeerPubkey, "");
    set_window_text(m_hEditFingerprint, "");
    
    update_ui();
    show_status("New keypair generated");
}

void MainWindow::update_ui() {
    // Update my public key display
    std::string pubkey = m_crypto->get_public_key_base64();
    set_window_text(m_hEditMyPubkey, pubkey);

    // Update fingerprint if session is established
    update_fingerprint();
}

void MainWindow::update_fingerprint() {
    if (m_crypto->is_session_established()) {
        std::string fingerprint = m_crypto->get_shared_key_fingerprint();
        set_window_text(m_hEditFingerprint, fingerprint);
    } else {
        set_window_text(m_hEditFingerprint, "");
    }
}

void MainWindow::show_error(const std::string& error) {
    std::wstring wmsg = utils::string_to_wstring("Error: " + error);
    MessageBox(m_hwnd, wmsg.c_str(), L"Error", MB_OK | MB_ICONERROR);
}

void MainWindow::show_status(const std::string& status) {
    set_window_text(m_hStaticStatus, status);
}

std::string MainWindow::get_window_text(HWND hwnd) {
    int len = GetWindowTextLength(hwnd);
    if (len == 0) return "";

    std::wstring wtext(len + 1, L'\0');
    GetWindowText(hwnd, &wtext[0], len + 1);
    wtext.resize(len);

    return utils::wstring_to_string(wtext);
}

void MainWindow::set_window_text(HWND hwnd, const std::string& text) {
    std::wstring wtext = utils::string_to_wstring(text);
    SetWindowText(hwnd, wtext.c_str());
}

void MainWindow::copy_to_clipboard(const std::string& text) {
    if (!OpenClipboard(m_hwnd)) return;

    EmptyClipboard();

    std::wstring wtext = utils::string_to_wstring(text);
    SIZE_T size = (wtext.length() + 1) * sizeof(wchar_t);
    HGLOBAL hClipboardData = GlobalAlloc(GMEM_DDESHARE, size);

    if (hClipboardData) {
        wchar_t* pchData = static_cast<wchar_t*>(GlobalLock(hClipboardData));
        if (pchData) {
            wcscpy_s(pchData, wtext.length() + 1, wtext.c_str());
            GlobalUnlock(hClipboardData);
            SetClipboardData(CF_UNICODETEXT, hClipboardData);
        }
    }

    CloseClipboard();
}

void MainWindow::update_scroll_info() {
    RECT clientRect;
    GetClientRect(m_hwnd, &clientRect);
    int clientHeight = clientRect.bottom - clientRect.top;
    
    // Reserve space for status bar at bottom
    const int statusHeight = 25;
    clientHeight -= statusHeight;
    
    SCROLLINFO si = {};
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = m_contentHeight;
    si.nPage = clientHeight;
    si.nPos = m_scrollPos;
    
    SetScrollInfo(m_hwnd, SB_VERT, &si, TRUE);
}

void MainWindow::scroll_window(int delta) {
    RECT clientRect;
    GetClientRect(m_hwnd, &clientRect);
    int clientHeight = clientRect.bottom - clientRect.top;
    
    // Reserve space for status bar at bottom
    const int statusHeight = 25;
    clientHeight -= statusHeight;
    
    int newScrollPos = m_scrollPos + delta;
    int maxScroll = std::max(0, m_contentHeight - clientHeight);
    
    // Clamp scroll position
    newScrollPos = std::max(0, std::min(newScrollPos, maxScroll));
    
    if (newScrollPos != m_scrollPos) {
        int scrollDelta = newScrollPos - m_scrollPos;
        m_scrollPos = newScrollPos;
        
        // Scroll window contents but exclude status bar
        RECT scrollRect = clientRect;
        scrollRect.bottom -= statusHeight; // Don't scroll the status bar
        ScrollWindow(m_hwnd, 0, -scrollDelta, &scrollRect, &scrollRect);
        
        // Update scroll bar
        SetScrollPos(m_hwnd, SB_VERT, m_scrollPos, TRUE);
        
        // Force repaint
        UpdateWindow(m_hwnd);
    }
}
#pragma once

#include "crypto_engine.h"
#include <windows.h>
#include <memory>

class MainWindow {
public:
    MainWindow();
    ~MainWindow();

    // Disable copy constructor and assignment operator
    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    // Window operations
    bool create();
    void show();
    void message_loop();

    // Window procedure
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

private:
    // Control IDs
    enum ControlID {
        ID_EDIT_MY_PUBKEY = 1001,
        ID_BUTTON_COPY_PUBKEY = 1002,
        ID_EDIT_PEER_PUBKEY = 1003,
        ID_BUTTON_SET_PEER_KEY = 1004,
        ID_EDIT_FINGERPRINT = 1005,
        ID_EDIT_PLAINTEXT = 1006,
        ID_BUTTON_ENCRYPT = 1007,
        ID_EDIT_CIPHERTEXT_OUT = 1008,
        ID_BUTTON_COPY_CIPHER = 1009,
        ID_EDIT_CIPHERTEXT_IN = 1010,
        ID_BUTTON_DECRYPT = 1011,
        ID_EDIT_PLAINTEXT_OUT = 1012,
        ID_BUTTON_NEW_KEYPAIR = 1013,
        ID_STATIC_STATUS = 1014
    };

    HWND m_hwnd;
    HINSTANCE m_hInstance;
    std::unique_ptr<CryptoEngine> m_crypto;

    // Scrolling support
    int m_scrollPos;
    int m_contentHeight;
    static const int SCROLL_LINE_HEIGHT = 20;
    static const int WINDOW_WIDTH = 800;
    static const int WINDOW_HEIGHT = 600;

    // Control handles
    HWND m_hEditMyPubkey;
    HWND m_hButtonCopyPubkey;
    HWND m_hEditPeerPubkey;
    HWND m_hButtonSetPeerKey;
    HWND m_hEditFingerprint;
    HWND m_hEditPlaintext;
    HWND m_hButtonEncrypt;
    HWND m_hEditCiphertextOut;
    HWND m_hButtonCopyCipher;
    HWND m_hEditCiphertextIn;
    HWND m_hButtonDecrypt;
    HWND m_hEditPlaintextOut;
    HWND m_hButtonNewKeypair;
    HWND m_hStaticStatus;

    // Message handlers
    LRESULT handle_create();
    LRESULT handle_command(WPARAM wParam, LPARAM lParam);
    LRESULT handle_destroy();
    LRESULT handle_vscroll(WPARAM wParam, LPARAM lParam);
    LRESULT handle_mousewheel(WPARAM wParam, LPARAM lParam);
    LRESULT handle_size(WPARAM wParam, LPARAM lParam);

    // Button actions
    void on_copy_pubkey();
    void on_set_peer_key();
    void on_encrypt();
    void on_copy_cipher();
    void on_decrypt();
    void on_new_keypair();

    // UI updates
    void update_ui();
    void update_fingerprint();
    void show_error(const std::string& error);
    void show_status(const std::string& status);
    void update_scroll_info();
    void scroll_window(int delta);

    // Utility functions
    std::string get_window_text(HWND hwnd);
    void set_window_text(HWND hwnd, const std::string& text);
    void copy_to_clipboard(const std::string& text);
};
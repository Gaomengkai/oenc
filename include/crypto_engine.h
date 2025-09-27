#pragma once

#include <string>
#include <vector>
#include <memory>

// Forward declaration to avoid including sodium.h in header
struct crypto_kx_keypair;
struct crypto_session_keys;

class CryptoEngine {
public:
    CryptoEngine();
    ~CryptoEngine();

    // Disable copy constructor and assignment operator
    CryptoEngine(const CryptoEngine&) = delete;
    CryptoEngine& operator=(const CryptoEngine&) = delete;

    // Key exchange operations
    bool generate_keypair();
    std::string get_public_key_base64() const;
    bool set_peer_public_key(const std::string& peer_public_key_base64);
    bool compute_shared_keys();
    std::string get_shared_key_fingerprint() const;
    
    // Encryption/Decryption operations
    std::string encrypt_message(const std::string& plaintext);
    std::string decrypt_message(const std::string& ciphertext_base64);
    
    // Status checks
    bool is_keypair_generated() const;
    bool is_peer_key_set() const;
    bool is_session_established() const;
    
    // Error handling
    std::string get_last_error() const;

private:
    struct Impl;
    std::unique_ptr<Impl> pImpl;
    
    void set_error(const std::string& error);
};
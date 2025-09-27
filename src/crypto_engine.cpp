#include "crypto_engine.h"
#include "utils.h"

#ifdef NO_CRYPTO
// Mock implementation when libsodium is not available
#include <cstring>
#include <random>

// Mock constants
#define crypto_kx_PUBLICKEYBYTES 32
#define crypto_kx_SECRETKEYBYTES 32
#define crypto_kx_SESSIONKEYBYTES 32
#define crypto_aead_chacha20poly1305_ABYTES 16
#define crypto_aead_chacha20poly1305_NPUBBYTES 12
#define crypto_generichash_BYTES_MIN 16

#else
#include <sodium.h>
#include <cstring>
#include <random>
#endif

// Private implementation to hide libsodium details from header
struct CryptoEngine::Impl {
    // X25519 keypair (32 bytes each)
    unsigned char public_key[crypto_kx_PUBLICKEYBYTES];
    unsigned char private_key[crypto_kx_SECRETKEYBYTES];
    
    // Peer's public key
    unsigned char peer_public_key[crypto_kx_PUBLICKEYBYTES];
    
    // Shared session keys for encryption/decryption
    unsigned char rx_key[crypto_kx_SESSIONKEYBYTES]; // receiving key
    unsigned char tx_key[crypto_kx_SESSIONKEYBYTES]; // transmission key
    
    // Status flags
    bool keypair_generated = false;
    bool peer_key_set = false;
    bool session_established = false;
    
    // Error message
    std::string last_error;
    
    Impl() {
#ifdef NO_CRYPTO
        // Mock initialization when libsodium is not available
        last_error = "WARNING: Running in mock mode without libsodium - NOT SECURE!";
#else
        // Initialize libsodium
        if (sodium_init() < 0) {
            last_error = "Failed to initialize libsodium";
        }
#endif
        
        // Zero out all keys
        std::memset(public_key, 0, sizeof(public_key));
        std::memset(private_key, 0, sizeof(private_key));
        std::memset(peer_public_key, 0, sizeof(peer_public_key));
        std::memset(rx_key, 0, sizeof(rx_key));
        std::memset(tx_key, 0, sizeof(tx_key));
    }
    
    ~Impl() {
        // Securely zero out all sensitive data
#ifdef NO_CRYPTO
        std::memset(private_key, 0, sizeof(private_key));
        std::memset(peer_public_key, 0, sizeof(peer_public_key));
        std::memset(rx_key, 0, sizeof(rx_key));
        std::memset(tx_key, 0, sizeof(tx_key));
#else
        sodium_memzero(private_key, sizeof(private_key));
        sodium_memzero(peer_public_key, sizeof(peer_public_key));
        sodium_memzero(rx_key, sizeof(rx_key));
        sodium_memzero(tx_key, sizeof(tx_key));
#endif
    }
};

CryptoEngine::CryptoEngine() : pImpl(std::make_unique<Impl>()) {
}

CryptoEngine::~CryptoEngine() = default;

bool CryptoEngine::generate_keypair() {
#ifdef NO_CRYPTO
    // Mock implementation - generates random-looking keys
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 255);
    
    for (int i = 0; i < crypto_kx_PUBLICKEYBYTES; ++i) {
        pImpl->public_key[i] = static_cast<unsigned char>(dis(gen));
    }
    for (int i = 0; i < crypto_kx_SECRETKEYBYTES; ++i) {
        pImpl->private_key[i] = static_cast<unsigned char>(dis(gen));
    }
    
    pImpl->keypair_generated = true;
    return true;
#else
    if (crypto_kx_keypair(pImpl->public_key, pImpl->private_key) != 0) {
        set_error("Failed to generate X25519 keypair");
        return false;
    }
    
    pImpl->keypair_generated = true;
    return true;
#endif
}

std::string CryptoEngine::get_public_key_base64() const {
    if (!pImpl->keypair_generated) {
        return "";
    }
    
    std::vector<unsigned char> key_vector(pImpl->public_key, 
                                          pImpl->public_key + crypto_kx_PUBLICKEYBYTES);
    return utils::base64_encode(key_vector);
}

bool CryptoEngine::set_peer_public_key(const std::string& peer_public_key_base64) {
    try {
        std::vector<unsigned char> decoded = utils::base64_decode(peer_public_key_base64);
        
        if (decoded.size() != crypto_kx_PUBLICKEYBYTES) {
            set_error("Invalid peer public key size");
            return false;
        }
        
        std::memcpy(pImpl->peer_public_key, decoded.data(), crypto_kx_PUBLICKEYBYTES);
        pImpl->peer_key_set = true;
        pImpl->session_established = false; // Reset session when peer key changes
        
        return true;
    } catch (const std::exception& e) {
        set_error("Failed to decode peer public key: " + std::string(e.what()));
        return false;
    }
}

bool CryptoEngine::compute_shared_keys() {
    if (!pImpl->keypair_generated || !pImpl->peer_key_set) {
        set_error("Keypair or peer key not set");
        return false;
    }
    
#ifdef NO_CRYPTO
    // Mock implementation - use consistent key derivation
    // Create a simple XOR-based key derivation for consistent results
    for (int i = 0; i < crypto_kx_SESSIONKEYBYTES; ++i) {
        pImpl->rx_key[i] = pImpl->public_key[i % crypto_kx_PUBLICKEYBYTES] ^ 
                          pImpl->peer_public_key[i % crypto_kx_PUBLICKEYBYTES];
        pImpl->tx_key[i] = pImpl->rx_key[i]; // Use same key for both directions in mock
    }
    
    pImpl->session_established = true;
    return true;
#else
    // Determine role based on public key comparison to ensure consistent behavior
    int cmp = memcmp(pImpl->public_key, pImpl->peer_public_key, crypto_kx_PUBLICKEYBYTES);
    
    if (cmp < 0) {
        // We are "client" - our public key is lexicographically smaller
        if (crypto_kx_client_session_keys(pImpl->rx_key, pImpl->tx_key,
                                          pImpl->public_key, pImpl->private_key,
                                          pImpl->peer_public_key) != 0) {
            set_error("Failed to compute client session keys");
            return false;
        }
    } else {
        // We are "server" - our public key is lexicographically larger or equal
        if (crypto_kx_server_session_keys(pImpl->rx_key, pImpl->tx_key,
                                          pImpl->public_key, pImpl->private_key,
                                          pImpl->peer_public_key) != 0) {
            set_error("Failed to compute server session keys");
            return false;
        }
    }
    
    pImpl->session_established = true;
    return true;
#endif
}

std::string CryptoEngine::get_shared_key_fingerprint() const {
    if (!pImpl->session_established) {
        return "";
    }
    
#ifdef NO_CRYPTO
    // Mock fingerprint
    std::vector<unsigned char> fingerprint(8);
    for (int i = 0; i < 8; ++i) {
        fingerprint[i] = pImpl->tx_key[i];
    }
    return utils::bytes_to_hex(fingerprint);
#else
    // Create fingerprint by hashing the transmission key
    unsigned char hash[crypto_generichash_BYTES_MIN];
    crypto_generichash(hash, sizeof(hash), pImpl->tx_key, crypto_kx_SESSIONKEYBYTES, 
                       nullptr, 0);
    
    // Convert first 8 bytes to hex for display
    std::vector<unsigned char> fingerprint(hash, hash + 8);
    return utils::bytes_to_hex(fingerprint);
#endif
}

std::string CryptoEngine::encrypt_message(const std::string& plaintext) {
    if (!pImpl->session_established) {
        set_error("Session not established");
        return "";
    }
    
#ifdef NO_CRYPTO
    // Mock encryption - just base64 encode the plaintext (NOT SECURE!)
    std::vector<unsigned char> mock_nonce(crypto_aead_chacha20poly1305_NPUBBYTES, 0xAA);
    std::vector<unsigned char> plaintext_bytes(plaintext.begin(), plaintext.end());
    
    // Simulate adding authentication tag
    for (int i = 0; i < crypto_aead_chacha20poly1305_ABYTES; ++i) {
        plaintext_bytes.push_back(0xBB);
    }
    
    std::vector<unsigned char> result;
    result.insert(result.end(), mock_nonce.begin(), mock_nonce.end());
    result.insert(result.end(), plaintext_bytes.begin(), plaintext_bytes.end());
    
    return utils::base64_encode(result);
#else
    // Prepare plaintext
    const unsigned char* message = reinterpret_cast<const unsigned char*>(plaintext.c_str());
    size_t message_len = plaintext.length();
    
    // Prepare ciphertext buffer (message + tag)
    std::vector<unsigned char> ciphertext(message_len + crypto_aead_chacha20poly1305_ABYTES);
    
    // Generate random nonce
    unsigned char nonce[crypto_aead_chacha20poly1305_NPUBBYTES];
    randombytes_buf(nonce, sizeof(nonce));
    
    // Encrypt using ChaCha20-Poly1305
    unsigned long long ciphertext_len;
    if (crypto_aead_chacha20poly1305_encrypt(ciphertext.data(), &ciphertext_len,
                                             message, message_len,
                                             nullptr, 0, // No additional data
                                             nullptr, nonce, pImpl->tx_key) != 0) {
        set_error("Encryption failed");
        return "";
    }
    
    // Combine nonce + ciphertext for transmission
    std::vector<unsigned char> result;
    result.insert(result.end(), nonce, nonce + sizeof(nonce));
    result.insert(result.end(), ciphertext.begin(), ciphertext.begin() + ciphertext_len);
    
    return utils::base64_encode(result);
#endif
}

std::string CryptoEngine::decrypt_message(const std::string& ciphertext_base64) {
    if (!pImpl->session_established) {
        set_error("Session not established");
        return "";
    }
    
    try {
        // Decode base64
        std::vector<unsigned char> data = utils::base64_decode(ciphertext_base64);
        
        if (data.size() < crypto_aead_chacha20poly1305_NPUBBYTES + 
                          crypto_aead_chacha20poly1305_ABYTES) {
            set_error("Ciphertext too short");
            return "";
        }
        
#ifdef NO_CRYPTO
        // Mock decryption - extract the "plaintext" part (NOT SECURE!)
        size_t nonce_size = crypto_aead_chacha20poly1305_NPUBBYTES;
        size_t auth_tag_size = crypto_aead_chacha20poly1305_ABYTES;
        
        if (data.size() < nonce_size + auth_tag_size) {
            set_error("Invalid mock ciphertext format");
            return "";
        }
        
        // Extract the middle part (simulated ciphertext without nonce and tag)
        auto start = data.begin() + nonce_size;
        auto end = data.end() - auth_tag_size;
        
        return std::string(start, end);
#else
        // Extract nonce and ciphertext
        const unsigned char* nonce = data.data();
        const unsigned char* ciphertext = data.data() + crypto_aead_chacha20poly1305_NPUBBYTES;
        size_t ciphertext_len = data.size() - crypto_aead_chacha20poly1305_NPUBBYTES;
        
        // Prepare plaintext buffer
        std::vector<unsigned char> plaintext(ciphertext_len - crypto_aead_chacha20poly1305_ABYTES);
        
        // Decrypt using ChaCha20-Poly1305
        unsigned long long plaintext_len;
        if (crypto_aead_chacha20poly1305_decrypt(plaintext.data(), &plaintext_len,
                                                 nullptr,
                                                 ciphertext, ciphertext_len,
                                                 nullptr, 0, // No additional data
                                                 nonce, pImpl->rx_key) != 0) {
            set_error("Decryption failed - message may be corrupted or tampered");
            return "";
        }
        
        // Convert to string
        return std::string(reinterpret_cast<const char*>(plaintext.data()), plaintext_len);
#endif
        
    } catch (const std::exception& e) {
        set_error("Failed to decode ciphertext: " + std::string(e.what()));
        return "";
    }
}

bool CryptoEngine::is_keypair_generated() const {
    return pImpl->keypair_generated;
}

bool CryptoEngine::is_peer_key_set() const {
    return pImpl->peer_key_set;
}

bool CryptoEngine::is_session_established() const {
    return pImpl->session_established;
}

std::string CryptoEngine::get_last_error() const {
    return pImpl->last_error;
}

void CryptoEngine::set_error(const std::string& error) {
    pImpl->last_error = error;
}
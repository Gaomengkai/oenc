#pragma once

#include <string>
#include <vector>

namespace utils {
    
    // Base64 encoding/decoding
    std::string base64_encode(const std::vector<unsigned char>& data);
    std::vector<unsigned char> base64_decode(const std::string& encoded);
    
    // Hexadecimal formatting
    std::string bytes_to_hex(const std::vector<unsigned char>& data);
    std::vector<unsigned char> hex_to_bytes(const std::string& hex);
    
    // String conversion utilities
    std::wstring string_to_wstring(const std::string& str);
    std::string wstring_to_string(const std::wstring& wstr);
    
    // Safe memory operations
    void secure_zero_memory(void* ptr, size_t size);
    
} // namespace utils
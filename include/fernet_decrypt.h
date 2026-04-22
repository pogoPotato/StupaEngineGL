// fernet_decrypt.h
// Fernet decryption implementation for Stupa cooked assets
// Requires OpenSSL library: link with -lssl -lcrypto
//i have not implemented it yet but here is the header file for it and i wont implement it until i need to use it for something so yeah also 
//i have a vulkan engine this engine sucks 
#ifndef FERNET_DECRYPT_H
#define FERNET_DECRYPT_H

#include <string>
#include <vector>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/err.h>

// Base64 decode helper
static std::vector<unsigned char> Base64Decode(const std::string& encoded) {
    BIO *bio, *b64;
    size_t decodeLen = encoded.size();
    std::vector<unsigned char> buffer(decodeLen);
    
    bio = BIO_new_mem_buf((void*)encoded.data(), -1);
    b64 = BIO_new(BIO_f_base64());
    bio = BIO_push(b64, bio);
    
    BIO_set_flags(bio, BIO_FLAGS_BASE64_NO_NL);
    int len = BIO_read(bio, buffer.data(), encoded.length());
    BIO_free_all(bio);
    
    if(len > 0) {
        buffer.resize(len);
    }
    
    return buffer;
}

// Base64 URL-safe decode (handles - and _ characters)
static std::vector<unsigned char> Base64UrlDecode(std::string encoded) {
    // Replace URL-safe characters
    for(char& c : encoded) {
        if(c == '-') c = '+';
        if(c == '_') c = '/';
    }
    
    // Add padding if needed
    while(encoded.size() % 4) {
        encoded += '=';
    }
    
    return Base64Decode(encoded);
}

class FernetDecryptor {
private:
    std::vector<unsigned char> signingKey;
    std::vector<unsigned char> encryptionKey;
    
public:
    FernetDecryptor(const std::string& base64Key) {
        // Decode the base64 key
        std::vector<unsigned char> key = Base64UrlDecode(base64Key);
        
        if(key.size() != 32) {
            throw std::runtime_error("Invalid Fernet key size. Expected 32 bytes.");
        }
        
        // Split key into signing and encryption keys
        signingKey.assign(key.begin(), key.begin() + 16);
        encryptionKey.assign(key.begin() + 16, key.end());
    }
    
    std::vector<unsigned char> Decrypt(const std::vector<unsigned char>& encryptedData) {
        if(encryptedData.empty()) {
            throw std::runtime_error("Empty encrypted data");
        }
        
        // Fernet format: Version (1 byte) | Timestamp (8 bytes) | IV (16 bytes) | Ciphertext | HMAC (32 bytes)
        if(encryptedData.size() < 57) { // Min size: 1 + 8 + 16 + 0 + 32
            throw std::runtime_error("Encrypted data too short");
        }
        
        // Extract components
        size_t pos = 0;
        unsigned char version = encryptedData[pos++];
        
        if(version != 0x80) {
            throw std::runtime_error("Invalid Fernet version");
        }
        
        // Skip timestamp (8 bytes)
        pos += 8;
        
        // Extract IV (16 bytes)
        std::vector<unsigned char> iv(encryptedData.begin() + pos, 
                                       encryptedData.begin() + pos + 16);
        pos += 16;
        
        // Extract ciphertext (everything except last 32 bytes for HMAC)
        size_t ciphertextLen = encryptedData.size() - pos - 32;
        std::vector<unsigned char> ciphertext(encryptedData.begin() + pos, 
                                               encryptedData.begin() + pos + ciphertextLen);
        pos += ciphertextLen;
        
        // Extract HMAC (last 32 bytes)
        std::vector<unsigned char> receivedHmac(encryptedData.begin() + pos, 
                                                 encryptedData.end());
        
        // Verify HMAC
        std::vector<unsigned char> dataToVerify(encryptedData.begin(), 
                                                 encryptedData.end() - 32);
        
        unsigned char computedHmac[EVP_MAX_MD_SIZE];
        unsigned int hmacLen = 0;
        
        HMAC(EVP_sha256(), signingKey.data(), signingKey.size(),
             dataToVerify.data(), dataToVerify.size(),
             computedHmac, &hmacLen);
        
        if(hmacLen != 32 || memcmp(computedHmac, receivedHmac.data(), 32) != 0) {
            throw std::runtime_error("HMAC verification failed - data may be corrupted or tampered");
        }
        
        // Decrypt using AES-128-CBC
        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
        if(!ctx) {
            throw std::runtime_error("Failed to create cipher context");
        }
        
        std::vector<unsigned char> plaintext(ciphertext.size() + EVP_CIPHER_block_size(EVP_aes_128_cbc()));
        int len = 0;
        int plaintextLen = 0;
        
        if(1 != EVP_DecryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, 
                                    encryptionKey.data(), iv.data())) {
            EVP_CIPHER_CTX_free(ctx);
            throw std::runtime_error("Decryption init failed");
        }
        
        if(1 != EVP_DecryptUpdate(ctx, plaintext.data(), &len, 
                                   ciphertext.data(), ciphertext.size())) {
            EVP_CIPHER_CTX_free(ctx);
            throw std::runtime_error("Decryption failed");
        }
        plaintextLen = len;
        
        if(1 != EVP_DecryptFinal_ex(ctx, plaintext.data() + len, &len)) {
            EVP_CIPHER_CTX_free(ctx);
            throw std::runtime_error("Decryption finalization failed");
        }
        plaintextLen += len;
        
        EVP_CIPHER_CTX_free(ctx);
        
        plaintext.resize(plaintextLen);
        return plaintext;
    }
    
    // Convenience method for std::vector<char>
    std::vector<char> DecryptToChar(const std::vector<unsigned char>& encryptedData) {
        auto decrypted = Decrypt(encryptedData);
        return std::vector<char>(decrypted.begin(), decrypted.end());
    }
};

// Helper function to decrypt from file buffer
inline bool DecryptCookedFile(std::vector<char>& buffer, const std::string& key) {
    if(key.empty()) return true; // No decryption needed
    
    try {
        FernetDecryptor decryptor(key);
        
        // Convert char buffer to unsigned char
        std::vector<unsigned char> encrypted(buffer.begin(), buffer.end());
        
        // Decrypt
        std::vector<char> decrypted = decryptor.DecryptToChar(encrypted);
        
        // Replace buffer with decrypted data
        buffer = decrypted;
        
        return true;
    } catch(const std::exception& e) {
        std::cerr << "[ERROR] Decryption failed: " << e.what() << std::endl;
        return false;
    }
}

#endif // FERNET_DECRYPT_H
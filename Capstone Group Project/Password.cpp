// Password.cpp
// Stores passwords as salted hashes (PBKDF2-HMAC-SHA256) instead of plain text
// SHA-256 follows FIPS 180-4, HMAC follows RFC 2104, and PBKDF2 follows RFC 8018.
// The C++ standard library has no hashing for passwords, so it is written out here for this
// class project. A real system should use a maintained library instead.
#include "Password.h"
#include "Input.h" // for toInt()
#include <chrono>
#include <cstdint>
#include <random>
#include <vector>

typedef vector<uint8_t> Bytes;

static const int ITERATIONS = 100000; // slow on purpose, makes guessing expensive
static const size_t SALT_BYTES = 16;
static const size_t HASH_BYTES = 32;

static uint32_t rotateRight(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

// The running state of a SHA-256 calculation
struct Sha256 {
    uint32_t h[8];
};

static Sha256 startSha256() {
    Sha256 state = {{0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}};
    return state;
}

// Mix one block of 64 bytes into the state
static void addBlock(Sha256& state, const uint8_t* block) {
    static const uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    uint32_t w[64];
    for (int i = 0; i < 16; i++) {
        const uint8_t* p = block + i * 4;
        w[i] = (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
    }
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = rotateRight(w[i-15], 7) ^ rotateRight(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = rotateRight(w[i-2], 17) ^ rotateRight(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t v[8];
    for (int i = 0; i < 8; i++) v[i] = state.h[i];
    for (int i = 0; i < 64; i++) {
        uint32_t s1 = rotateRight(v[4], 6) ^ rotateRight(v[4], 11) ^ rotateRight(v[4], 25);
        uint32_t choose = (v[4] & v[5]) ^ (~v[4] & v[6]);
        uint32_t t1 = v[7] + s1 + choose + k[i] + w[i];
        uint32_t s0 = rotateRight(v[0], 2) ^ rotateRight(v[0], 13) ^ rotateRight(v[0], 22);
        uint32_t majority = (v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]);
        for (int j = 7; j > 0; j--) v[j] = v[j-1];
        v[4] += t1;
        v[0] = t1 + s0 + majority;
    }
    for (int i = 0; i < 8; i++) state.h[i] += v[i];
}

// Add the last bytes and the padding: a 1 bit, zeros, then the total length in bits
static Bytes finish(Sha256 state, Bytes data, uint64_t bytesBefore) {
    uint64_t bits = (bytesBefore + data.size()) * 8;
    data.push_back(0x80);
    while (data.size() % 64 != 56) data.push_back(0);
    for (int shift = 56; shift >= 0; shift -= 8) data.push_back(static_cast<uint8_t>(bits >> shift));
    for (size_t i = 0; i < data.size(); i += 64) addBlock(state, &data[i]);

    Bytes digest;
    for (uint32_t word : state.h) {
        for (int shift = 24; shift >= 0; shift -= 8) digest.push_back(static_cast<uint8_t>(word >> shift));
    }
    return digest;
}

static Bytes sha256(const Bytes& data) { return finish(startSha256(), data, 0); }

// Only one block is needed, because the hash is as long as one SHA-256 result
static Bytes pbkdf2(const string& password, Bytes salt, int iterations) {
    // HMAC always starts with the same two key blocks, so mix them in once and reuse the states
    Bytes key(password.begin(), password.end());
    if (key.size() > 64) key = sha256(key);
    key.resize(64, 0);
    Bytes innerKey, outerKey;
    for (uint8_t b : key) {
        innerKey.push_back(b ^ 0x36);
        outerKey.push_back(b ^ 0x5c);
    }
    Sha256 inner = startSha256(), outer = startSha256();
    addBlock(inner, &innerKey[0]);
    addBlock(outer, &outerKey[0]);

    salt.push_back(0); salt.push_back(0); salt.push_back(0); salt.push_back(1);
    Bytes u = finish(outer, finish(inner, salt, 64), 64);
    Bytes result = u;
    for (int i = 1; i < iterations; i++) {
        u = finish(outer, finish(inner, u, 64), 64);
        for (size_t j = 0; j < result.size(); j++) result[j] ^= u[j];
    }
    return result;
}

static string toHex(const Bytes& bytes) {
    const char* digits = "0123456789abcdef";
    string text;
    for (uint8_t b : bytes) {
        text += digits[b >> 4];
        text += digits[b & 15];
    }
    return text;
}

// Split a stored password into its parts, false if it is not in the hashed format
static bool parse(const string& stored, int& iterations, Bytes& salt, string& hash) {
    size_t first = stored.find('$');
    size_t second = first == string::npos ? first : stored.find('$', first + 1);
    size_t third = second == string::npos ? second : stored.find('$', second + 1);
    if (third == string::npos || stored.substr(0, first) != "pbkdf2") return false;

    string saltHex = stored.substr(second + 1, third - second - 1);
    hash = stored.substr(third + 1);
    if (!toInt(stored.substr(first + 1, second - first - 1), iterations)) return false;
    if (iterations < 1 || iterations > 10000000) return false;
    if (saltHex.length() != SALT_BYTES * 2 || hash.length() != HASH_BYTES * 2) return false;
    if ((saltHex + hash).find_first_not_of("0123456789abcdef") != string::npos) return false;

    salt.clear();
    for (size_t i = 0; i < saltHex.length(); i += 2) {
        salt.push_back(static_cast<uint8_t>(stoi(saltHex.substr(i, 2), nullptr, 16)));
    }
    return true;
}

string hashPassword(const string& password) {
    // Some older Windows compilers give the same random_device numbers on every run,
    // so the clock and a counter are mixed in to keep every salt different
    static uint32_t counter = 0;
    counter++;
    uint64_t now = static_cast<uint64_t>(chrono::high_resolution_clock::now().time_since_epoch().count());
    random_device device;
    Bytes seed;
    for (int i = 0; i < 8; i++) {
        uint32_t number = device();
        for (int shift = 0; shift < 32; shift += 8) seed.push_back(static_cast<uint8_t>(number >> shift));
    }
    for (int shift = 0; shift < 64; shift += 8) seed.push_back(static_cast<uint8_t>(now >> shift));
    for (int shift = 0; shift < 32; shift += 8) seed.push_back(static_cast<uint8_t>(counter >> shift));
    Bytes salt = sha256(seed);
    salt.resize(SALT_BYTES);

    return "pbkdf2$" + to_string(ITERATIONS) + "$" + toHex(salt) + "$" + toHex(pbkdf2(password, salt, ITERATIONS));
}

bool checkPassword(const string& password, const string& stored) {
    int iterations;
    Bytes salt;
    string hash;
    if (!parse(stored, iterations, salt, hash)) return false;

    // compare every character, so the time taken does not reveal how much matched
    string attempt = toHex(pbkdf2(password, salt, iterations));
    int difference = 0;
    for (size_t i = 0; i < attempt.length(); i++) difference |= attempt[i] ^ hash[i];
    return difference == 0;
}

bool isHashed(const string& stored) {
    int iterations;
    Bytes salt;
    string hash;
    return parse(stored, iterations, salt, hash);
}

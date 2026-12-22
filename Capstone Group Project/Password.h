// Password.h
// Stores passwords as salted hashes (PBKDF2-HMAC-SHA256) instead of plain text
#ifndef PASSWORD_H
#define PASSWORD_H

#include <string>
using namespace std;

// Result looks like: pbkdf2$100000$<salt in hex>$<hash in hex>
string hashPassword(const string& password);
bool checkPassword(const string& password, const string& stored);
bool isHashed(const string& stored);

#endif

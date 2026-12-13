#ifndef PASSWORD_H
#define PASSWORD_H

// Passwords are never stored as they are typed. The data files keep a hash:
// a 64-bit FNV-1a hash of "<account id>:<password>", written as 16 hex
// digits. The account id works as a salt, so two people with the same
// password get different hashes.
//
// FNV-1a is a simple hash written by hand for this project (no libraries are
// allowed). Real systems use slow hashes made for passwords, like bcrypt.

#include <string>

std::string hashPassword(const std::string& accountId, const std::string& password);

// True if the text looks like a stored hash: exactly 16 hex digits (0-9, a-f).
bool isPasswordHash(const std::string& text);

// A new password must be 4 to 30 characters without spaces.
bool isValidPassword(const std::string& password, std::string& error);

#endif // PASSWORD_H

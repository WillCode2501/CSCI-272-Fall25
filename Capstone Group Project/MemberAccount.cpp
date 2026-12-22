// MemberAccount.cpp
// Stores member account information for the library system

#include "MemberAccount.h"
#include <iomanip>
#include "FileStore.h"
#include "Password.h"

// Full constructor, fills everything
MemberAccount::MemberAccount(const string& username, const string& password, const string& name, const string& email, const string& memberID, const string& role) {
    this->username = username;
    this->password = password;
    this->name = name;
    this->email = email;
    this->memberID = memberID;
    this->role = role;
}

// Simple constructor, fill only username and password, everything else default
MemberAccount::MemberAccount(const string& username, const string& password) {
    this->username = username;
    this->password = password;
    this->name = "";
    this->email = "";
    this->memberID = "";
    this->role = "user";
}

// Default constructor
MemberAccount::MemberAccount() {
    this->username = "";
    this->password = "";
    this->name = "";
    this->email = "";
    this->memberID = "";
    this->role = "user";
}

// Getters (read without modifying data)
string MemberAccount::getUsername() const {return username;}
string MemberAccount::getPassword() const {return password;}
string MemberAccount::getName() const {return name;}
string MemberAccount::getEmail() const {return email;}
string MemberAccount::getMemberID() const {return memberID;}
string MemberAccount::getRole() const {return role;}

// Setters (update data)
void MemberAccount::setUsername(const string& username) {this->username = username;}
void MemberAccount::setPassword(const string& password) {this->password = password;}
void MemberAccount::setName(const string& name) {this->name = name;}
void MemberAccount::setEmail(const string& email) {this->email = email;}
void MemberAccount::setMemberID(const string& memberID) {this->memberID = memberID;}
void MemberAccount::setRole(const string& role) {this->role = role;}

// Check if login credentials match
bool MemberAccount::login(const string& username, const string& password) const {
    return (this->username == username && checkPassword(password, this->password));
}

// Check if member is staff
bool MemberAccount::isStaff() const {
    return (role == "staff");
}

// check if member is user
string MemberAccount::roleLabel() const {
	return role;
}

// Returns member info as readable string
string MemberAccount::toString() const {
    return "Username: " + username + 
		   " | Name: " + name + 
		   " | Email: " + email + 
           " | ID: " + memberID + 
		   " | Role: " + roleLabel();
}

// Returns member info in file format (pipe-separated)
string MemberAccount::toFileFormat() const {
    return username + "|" + password + "|" + name + "|" + email + "|" + memberID + "|" + role;
}

// Display member info in formatted columns
void MemberAccount::display() const {
    cout << setw(15) << left << username
         << setw(20) << left << name
         << setw(25) << left << email
         << setw(10) << left << memberID
         << setw(10) << left << roleLabel() << endl;
}

// Read line load from file
vector<MemberAccount*> MemberAccount::loadFromFile(const string& filename) {
    vector<MemberAccount*> members;
    for (const Record& record : readRecords(filename, 6, 6)) {
        const vector<string>& f = record.fields;
        // older files hold plain text passwords, turn them into hashes
        string password = isHashed(f[1]) ? f[1] : hashPassword(f[1]);

        if (f[5] == "staff") {
            members.push_back(new StaffAccount(f[0], password, f[2], f[3], f[4], "staff"));
        } else if (f[5] == "user") {
            members.push_back(new UserAccount(f[0], password, f[2], f[3], f[4], "user"));
        } else {
            stopOnBadLine(filename, record.lineNumber, "the role must be staff or user");
        }
    }
    return members;
}

// Save data to file
void MemberAccount::saveToFile(const vector<MemberAccount*>& members, const string& filename) {
    vector<string> lines;
    for (const MemberAccount* member : members) lines.push_back(member->toFileFormat());
    writeLines(filename, lines);
}

// StaffAccout override
bool StaffAccount::isStaff() const { return true;}
string StaffAccount::roleLabel() const { return "staff";}


// UserAccount override
bool UserAccount::isStaff() const { return false;}
string UserAccount::roleLabel() const { return "user";}




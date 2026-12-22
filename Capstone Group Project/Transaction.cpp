// Transaction.cpp
// Stores Transaction data: loan date, due date, and member who loaned
#include "Transaction.h"
#include <iomanip>
#include "FileStore.h"

// Full constructor
Transaction::Transaction(const string& bookTitle, const string& member, const string& loanDate, const string& dueDate, const string& returnDate, const string& status) {
    this->bookTitle = bookTitle;
    this->member = member;
    this->loanDate = loanDate;
    this->dueDate = dueDate;
    this->returnDate = returnDate;
    this->status = status;
}
// Constructor for new loan (no return date yet)
Transaction::Transaction(const string& bookTitle, const string& member, const string& loanDate, const string& dueDate) {
    this->bookTitle = bookTitle;
    this->member = member;
    this->loanDate = loanDate;
    this->dueDate = dueDate;
    this->returnDate = "";
    this->status = "checked out";
}

// Default constructor
Transaction::Transaction() {
    this->bookTitle = "";
    this->member = "";
    this->loanDate = "";
    this->dueDate = "";
    this->returnDate = "";
    this->status = "";
}

// Getters
string Transaction::getBookTitle() const { return bookTitle; }
string Transaction::getMember() const { return member; }
string Transaction::getLoanDate() const { return loanDate; }
string Transaction::getDueDate() const { return dueDate; }
string Transaction::getReturnDate() const { return returnDate; }
string Transaction::getStatus() const { return status; }
string Transaction::getIsbn() const { return isbn; }
bool Transaction::isOpen() const { return status == "checked out"; }

// Setters
void Transaction::setBookTitle(const string& bookTitle) { this->bookTitle = bookTitle; }
void Transaction::setMember(const string& member) { this->member = member; }
void Transaction::setLoanDate(const string& loanDate) { this->loanDate = loanDate; }
void Transaction::setDueDate(const string& dueDate) { this->dueDate = dueDate; }
void Transaction::setReturnDate(const string& returnDate) { this->returnDate = returnDate; }
void Transaction::setStatus(const string& status) { this->status = status; }
void Transaction::setIsbn(const string& isbn) { this->isbn = isbn; }

// Returns transaction data as a readable string
string Transaction::toString() const {
    return bookTitle + " | " + member + " | " + loanDate + " | " + dueDate + " | " + returnDate + " | " + status;
}

// Returns transaction data in file format (pipe-separated)
string Transaction::toFileFormat() const {
    return bookTitle + "|" + member + "|" + loanDate + "|" + dueDate + "|" + returnDate + "|" + status + "|" + isbn;
}

// Displays transaction data in formatted columns
void Transaction::display() const {
    cout << setw(25) << left << bookTitle
         << setw(15) << left << member
         << setw(12) << left << loanDate
         << setw(12) << left << dueDate
         << setw(12) << left << returnDate
         << setw(12) << left << status << endl;
}

// STAFF ONLY: Save all transactions to file
void Transaction::saveToFile(const vector<Transaction>& transactions, const string& filename) {
    vector<string> lines;
    for (const Transaction& t : transactions) lines.push_back(t.toFileFormat());
    writeLines(filename, lines);
}

// STAFF ONLY: Load all transactions from file
vector<Transaction> Transaction::loadFromFile(const string& filename) {
    vector<Transaction> transactions;
    for (const Record& record : readRecords(filename, 6, 7)) {
        const vector<string>& f = record.fields;
        if (f[5] != "checked out" && f[5] != "returned") {
            stopOnBadLine(filename, record.lineNumber, "the status must be checked out or returned");
        }
        Transaction t(f[0], f[1], f[2], f[3], f[4], f[5]);
        if (f.size() == 7) t.setIsbn(f[6]); // older files have no ISBN
        transactions.push_back(t);
    }
    return transactions;
}

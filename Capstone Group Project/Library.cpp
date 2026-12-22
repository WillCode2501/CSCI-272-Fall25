// Library.cpp
#include "Library.h"
#include "Input.h"
#include "Password.h"
#include <algorithm> // for max()
#include <cctype> // for tolower()

// Usernames that differ only in capital letters are too easy to mix up
static string lowerCase(string text) {
    for (char& c : text) c = tolower(static_cast<unsigned char>(c));
    return text;
}

Library::Library() {
loggedInMember = nullptr;
    loadData();
}

void Library::loadData() {
books = BookInfo::loadFromFile("bookinfo.txt");
    members = MemberAccount::loadFromFile("members.txt");    
transactions = Transaction::loadFromFile("transactions.txt");

// older transactions have no ISBN, fill it in when exactly one book has that title
for (Transaction& t: transactions) {
if (!t.getIsbn().empty()) continue;
int matches = 0;
string isbn;
for (const BookInfo& book: books) {
if (book.getTitle()==t.getBookTitle()) { matches++; isbn = book.getIsbn(); }
}
if (matches==1) t.setIsbn(isbn);
}
saveData(); // so plain text passwords do not stay in the file
}

Library::~Library() {
for (MemberAccount* member: members) delete member;
}

void Library::saveData() {  
BookInfo::saveToFile(books,"bookinfo.txt");
  MemberAccount::saveToFile(members,"members.txt");
Transaction::saveToFile(transactions,"transactions.txt");}

bool Library::login() {
cout<<"\n=== Login ===\n";
string username = readLine("Username: ");
string password = readLine("Password: ");

for (MemberAccount* member: members) {
if (member->login(username,password)) {
loggedInMember= member;
cout<<"\nWelcome, "<< loggedInMember->getName()<<"!\n";
return true; }
}
cout<<"\nLogin failed! Invalid username or password.\n";
return false;
}

void Library::logout() {
if (loggedInMember != nullptr){
cout<<"Goodbye, "<<loggedInMember->getName()<<"!\n";
loggedInMember=nullptr;
}}

bool Library::isLoggedIn() const {
return loggedInMember!=nullptr;
}

bool Library::isStaff() const {
return loggedInMember!=nullptr && loggedInMember->isStaff();}

void Library::AddBook() {
if(!isStaff()) {
cout<<"\n[Access denied - Staff only]\n";
    return; }

string title,author,isbn, genre;
      int copies;

cout<<"\n=== Add New Book ===\n";
title = readText("Title: ", true);
author = readText("Author: ", true);
isbn = readWord("ISBN: ");
for(const BookInfo& book: books) {
if(book.hasIsbn(isbn)) {
cout<<"A book with this ISBN already exists: "<<book.getTitle()<<endl;
return; }
}
genre = readText("Genre: ", false);
copies = readInt("Number of copies: ");
while(copies <=0) {
copies = readInt("Number of copies must be at least 1, try again: ");
}

BookInfo newBook(title,author,isbn,genre,copies);
books.push_back(newBook);
saveData();
cout<<"\nBook added successfully!\n";
}

void Library::RemoveBook(){
if(!isStaff()){
cout<<"\n[Access denied - Staff only]\n";
return; }

cout<<"\n=== Remove Book ===\n";
string isbn = readLine("Enter ISBN of book to remove: ");

for (auto it = books.begin(); it!= books.end(); ++it) {
if (it->hasIsbn(isbn)){
for (const Transaction& t: transactions) {
if (t.isOpen() && it->hasIsbn(t.getIsbn())) {
cout<<"This book is still checked out by "<<t.getMember()<<", return it first.\n";
return; }
}
cout<<"Removing: "<< it->getTitle()<<endl;
books.erase(it);
saveData();
cout<<"Book removed successfully!\n";
return;
}}
cout<<"Book not found.\n";
}

void Library::ViewBook() {
cout<<"\n=== Book Catalog ===\n";
cout<<setw(25)<<left<<"Title"<<setw(20)<<left<<"Author"
<<setw(15)<<left<<"ISBN"<<setw(12)<<left<<"Genre"<<setw(10)<<left<<"Available"<<endl;
cout<< string(82,'-')<< endl;

for(const BookInfo& book: books) {
book.display();
}
cout<<"\nTotal books: "<<books.size()<<endl;
}

string Library::generateMemberID() {
int maxID=0;
for(const MemberAccount* m: members){
string id = m->getMemberID();
int num;
if(!id.empty() && id[0]=='M' && toInt(id.substr(1),num)) {
maxID = max(maxID,num);
}}
int next = maxID +1;
string number = to_string(next);
while(number.length()<3) number = "0" + number; // M001, and M1000 after M999
return "M" + number;
}

void Library::AddMember() {
if(!isStaff()) {
cout<<"\n[Access denied - Staff only]\n";
return; }

string username,password,name,email,memberID,role;

cout<<"\n=== Add New Member ===\n";
username = readWord("Username: ");
for(const MemberAccount* m: members) {
if(lowerCase(m->getUsername())==lowerCase(username)) {
cout<<"This username is already taken.\n";
return; }
}
password = readWord("Password (at least 8 characters): ");
while(password.length()<8) {
password = readWord("Too short, use at least 8 characters: ");
}
password = hashPassword(password);
name = readText("Full Name: ", true);
email = readText("Email: ", false);
memberID = generateMemberID();
cout<<"Assigned Member ID: "<< memberID <<endl;

while(true){
role = readLine("Role (staff/user): ");
if(role=="staff" || role=="user") break;
cout<<"Invalid role. Please enter 'staff' or 'user'\n";
}

if(role=="staff") {
members.push_back(new StaffAccount(username,password,name,email,memberID,"staff"));
} else {
members.push_back(new UserAccount(username,password,name,email,memberID,"user"));
}

saveData();
cout<<"\nMember added successfully!\n";
}

void Library::RemoveMember() {
if(!isStaff()){
cout<<"\n[Access denied - Staff only]\n";
return; }

cout<<"\n=== Remove Member ===\n";
string memberID = readLine("Enter Member ID to remove: ");

for(auto it = members.begin(); it!= members.end(); ++it){
MemberAccount* acc = *it;
if(acc->getMemberID()==memberID){
// loggedInMember points to this account, deleting it would crash the next action
if(acc==loggedInMember) {
cout<<"You cannot remove the account you are logged in with.\n";
return; }
for (const Transaction& t: transactions) {
if (t.isOpen() && t.getMember()==acc->getUsername()) {
cout<<"This member still has a book checked out: "<<t.getBookTitle()<<endl;
return; }
}
cout<<"Removing: "<<acc->getName()<<endl;
delete acc;
members.erase(it);
saveData();
cout<<"Member removed successfully!\n";
return;
}}
cout<<"Member not found.\n";
}

void Library::viewAccount() {
if(!isStaff()) {
cout<<"\n[Access denied - Staff only]\n"; return; }

cout<<"\n=== Member Accounts ===\n";
cout<<setw(15)<<left<<"Username"<<setw(20)<<left<<"Name"<<setw(25)<<left<<"Email"
<<setw(10)<<left<<"Member ID"<<setw(10)<<left<<"Role"<<endl;
cout<<string(80,'-')<<endl;

for(const MemberAccount* member: members){
member->display();
}
cout<<"\nTotal members: "<< members.size()<<endl;
}

void Library::ViewTransaction(){
if(!isStaff()){
cout<<"\n[Access denied - Staff only]\n"; return; }

cout<<"\n=== Transaction Log ===\n";
cout<<setw(25)<<left<<"Book Title"<<setw(15)<<left<<"Member"
<<setw(12)<<left<<"Loan Date"<<setw(12)<<left<<"Due Date"
<<setw(12)<<left<<"Return Date"<<setw(12)<<left<<"Status"<<endl;

cout<< string(88,'-')<< endl;

for(const Transaction& t: transactions){
t.display();
}
cout<<"\nTotal transactions: "<<transactions.size()<<endl;
}

void Library::CheckoutBook(){
    if(!isLoggedIn()) {
        cout << "\n[Please login first]\n";
        return;
    }

    cout << "\n=== Checkout Book ===\n";
    string isbn = readLine("Enter ISBN of book to checkout: ");

    for (BookInfo& book : books) {
        if (book.hasIsbn(isbn)) {
            if (book.checkOut()) {
                string loanDate = readDate("Enter loan date (YYYY-MM-DD): ", "");
                string dueDate = readDate("Enter due date (YYYY-MM-DD): ", loanDate);

                Transaction newLoan(book.getTitle(),
                                    loggedInMember->getUsername(),
                                    loanDate,
                                    dueDate);
                newLoan.setIsbn(book.getIsbn());
                transactions.push_back(newLoan);
                saveData();
                cout << "Book checked out successfully!\n";
            } else {
                cout << "Sorry, no copies available.\n";
            }
            return;
        }
    }

    cout << "Book not found.\n";
}

void Library::ReturnBook(){
    if(!isLoggedIn()){
        cout<<"\n[Please login first]\n"; 
        return; 
    }

    cout<<"\n=== Return Book ===\n";
    string isbn = readLine("Enter ISBN of book to return: ");

    bool bookfound = false;

    for(BookInfo& book: books){
        if(book.hasIsbn(isbn)){
            bookfound=true;

            bool openloan=false;
            string borrower = loggedInMember->getUsername();
            // staff can take back a book for someone else, even if that account is gone
            if(isStaff()) {
                string other = readLine("Borrower's username (press Enter for yourself): ");
                if(!other.empty()) borrower = other;
            }

            for(Transaction& t: transactions){
                if(book.hasIsbn(t.getIsbn()) && t.getMember()==borrower && t.isOpen()){

                    book.returnBook();
                    string returnDate = readDate("Enter return date (YYYY-MM-DD): ", t.getLoanDate());

                    t.setReturnDate(returnDate);
                    t.setStatus("returned");
                    saveData();
                    cout<<"Book returned successfully!"<<endl;
                    openloan=true;
                    return;
                }
            }

            if(!openloan) cout<<borrower<<" does not have this book checked out."<<endl;
            return;
        }
    }
    if(!bookfound) cout<<"Book not found.\n";
}





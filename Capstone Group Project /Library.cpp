// Library.cpp
#include "Library.h"
#include <limits>
#include <algorithm> // for max()
#include <cctype> // for isdigit()
#include <cstdlib> // for exit()

// Stop the program when there is no more input, instead of asking forever
// Nothing is lost because every completed action is already saved
void stopIfInputEnded() {
    if (cin.eof()) {
        cout << "\nInput ended, closing the program.\n";
        exit(EXIT_FAILURE);
    }
}

// Discard the rest of the current input line
void clearLine() {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// Check for a real calendar date written as YYYY-MM-DD
bool isValidDate(const string& date) {
    if (date.length() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (int i = 0; i < 10; i++) {
        if (i != 4 && i != 7 && !isdigit(static_cast<unsigned char>(date[i]))) return false;
    }

    int year = stoi(date.substr(0, 4));
    int month = stoi(date.substr(5, 2));
    int day = stoi(date.substr(8, 2));
    if (year < 1900 || year > 2100 || month < 1 || month > 12) return false;

    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leapYear = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    if (leapYear) daysInMonth[1] = 29;
    return day >= 1 && day <= daysInMonth[month - 1];
}

// Ask until the date is valid and not before the earliest date (leave earliest empty for no limit)
// YYYY-MM-DD dates sort correctly as plain strings, so < compares them
string readDate(const string& prompt, const string& earliest) {
    string date;
    while (true) {
        cout << prompt;
        getline(cin, date);
        if (!isValidDate(date)) {
            stopIfInputEnded();
            cout << "Invalid date, use a real date as YYYY-MM-DD.\n";
        } else if (date < earliest) {
            cout << "Date cannot be before the loan date (" << earliest << ").\n";
        } else return date;
    }
}

// Ask for one line of text. '|' is refused because it separates the fields in the .txt files
string readText(const string& prompt, bool required) {
    string text;
    while (true) {
        cout << prompt;
        getline(cin, text);
        if (text.empty()) stopIfInputEnded();
        if (text.find('|') != string::npos) {
            cout << "The '|' character is not allowed, try again.\n";
        } else if (required && text.empty()) {
            cout << "This cannot be empty, try again.\n";
        } else return text;
    }
}

// Same as readText but without spaces, for values that are later read with cin >>
string readWord(const string& prompt) {
    while (true) {
        string text = readText(prompt, true);
        if (text.find_first_of(" \t") == string::npos) return text;
        cout << "Spaces are not allowed, try again.\n";
    }
}

template <typename T>
void InputValidation(T& input) { 
while (true) {
cin>> input;
if (cin.fail()) {
stopIfInputEnded();
cin.clear();
clearLine();
cout <<"Invalid input, try again!"<<endl;
} else 
break; }
}

Library::Library() {
loggedInMember = nullptr;
    loadData();
}

void Library::loadData() {
books = BookInfo::loadFromFile("bookinfo.txt");
    members = MemberAccount::loadFromFile("members.txt");    
transactions = Transaction::loadFromFile("transactions.txt");
}

void Library::saveData() {  
BookInfo::saveToFile(books,"bookinfo.txt");
  MemberAccount::saveToFile(members,"members.txt");
Transaction::saveToFile(transactions,"transactions.txt");}

bool Library::login() {
string username,   password;
cout<<"\n=== Login ===\n";
cout<<"Username: ";
cin>>username;
cout<<"Password: "; cin>>password;
stopIfInputEnded();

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

clearLine(); // clear leftover newline from the menu
cout<<"\n=== Add New Book ===\n";
title = readText("Title: ", true);
author = readText("Author: ", true);
isbn = readWord("ISBN: ");
for(const BookInfo& book: books) {
if(book.getIsbn()==isbn) {
cout<<"A book with this ISBN already exists: "<<book.getTitle()<<endl;
return; }
}
genre = readText("Genre: ", false);
cout<<"Number of copies: ";
InputValidation(copies);
while(copies <=0) {
cout<<"Number of copies must be at least 1, try again: ";
InputValidation(copies);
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

string isbn ;
cout<<"\n=== Remove Book ===\n";
cout<<"Enter ISBN of book to remove: ";
cin>>isbn;

for (auto it = books.begin(); it!= books.end(); ++it) {
if (it->getIsbn()==isbn){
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
if(id[0]=='M') {
int num = stoi(id.substr(1));
maxID = max(maxID,num);
}}
int next = maxID +1;
return "M" + string(3- to_string(next).length(), '0') + to_string(next);
}

void Library::AddMember() {
if(!isStaff()) {
cout<<"\n[Access denied - Staff only]\n";
return; }

string username,password,name,email,memberID,role;

clearLine(); // clear leftover newline from the menu
cout<<"\n=== Add New Member ===\n";
username = readWord("Username: ");
for(const MemberAccount* m: members) {
if(m->getUsername()==username) {
cout<<"This username is already taken.\n";
return; }
}
password = readWord("Password: ");
name = readText("Full Name: ", true);
email = readText("Email: ", false);
memberID = generateMemberID();
cout<<"Assigned Member ID: "<< memberID <<endl;

while(true){
cout<<"Role (staff/user): ";
getline(cin,role);
if(role=="staff" || role=="user") break;
stopIfInputEnded();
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

string memberID;
cout<<"\n=== Remove Member ===\n";
cout<<"Enter Member ID to remove: ";
cin>>memberID;

for(auto it = members.begin(); it!= members.end(); ++it){
MemberAccount* acc = *it;
if(acc->getMemberID()==memberID){
// loggedInMember points to this account, deleting it would crash the next action
if(acc==loggedInMember) {
cout<<"You cannot remove the account you are logged in with.\n";
return; }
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

    string isbn;
    cout << "\n=== Checkout Book ===\n";
    cout << "Enter ISBN of book to checkout: ";
    cin >> isbn;

    for (BookInfo& book : books) {
        if (book.getIsbn() == isbn) {
            if (book.checkOut()) {
                clearLine();  // clear leftover newline
                string loanDate = readDate("Enter loan date (YYYY-MM-DD): ", "");
                string dueDate = readDate("Enter due date (YYYY-MM-DD): ", loanDate);

                Transaction newLoan(book.getTitle(),
                                    loggedInMember->getUsername(),
                                    loanDate,
                                    dueDate);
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

    string isbn;
    cout<<"\n=== Return Book ===\n";
    cout<<"Enter ISBN of book to return: ";
    cin>>isbn;
    clearLine();

    bool bookfound = false;

    for(BookInfo& book: books){
        if(book.getIsbn()==isbn){
            bookfound=true;

            bool openloan=false;
            string currentUser = loggedInMember->getUsername();

            for(Transaction& t: transactions){
                if(t.getBookTitle()==book.getTitle() &&
                   t.getMember()== currentUser &&
                   t.getStatus()=="checked out"){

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

            if(!openloan) cout<<"You do not have this book checked out."<<endl;
            return;
        }
    }
    if(!bookfound) cout<<"Book not found.\n";
}





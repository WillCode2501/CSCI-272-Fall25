// Input.cpp
// Functions that ask the user for a value until it is valid
#include "Input.h"
#include <iostream>
#include <cctype> // for isdigit() and iscntrl()
#include <cstdlib> // for exit()

// Read a whole line, so leftover text can never reach the next question
string readLine(const string& prompt) {
    string line;
    cout << prompt;
    if (!getline(cin, line)) {
        // Every completed action is already saved, so nothing is lost by closing
        cout << "\nInput ended, closing the program.\n";
        exit(EXIT_FAILURE);
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}

// '|' separates the fields in the .txt files, and control characters can disturb the screen
string readText(const string& prompt, bool required) {
    while (true) {
        string text = readLine(prompt);
        bool allowed = true;
        for (char c : text) {
            if (c == '|' || iscntrl(static_cast<unsigned char>(c))) allowed = false;
        }
        if (!allowed) {
            cout << "The '|' character and control characters are not allowed, try again.\n";
        } else if (required && text.find_first_not_of(' ') == string::npos) {
            cout << "This cannot be empty, try again.\n";
        } else return text;
    }
}

string readWord(const string& prompt) {
    while (true) {
        string text = readText(prompt, true);
        if (text.find(' ') == string::npos) return text;
        cout << "Spaces are not allowed, try again.\n";
    }
}

// stoi alone accepts "12abc" as 12, so check that the whole text was used
bool toInt(const string& text, int& number) {
    try {
        size_t used = 0;
        int value = stoi(text, &used);
        if (used != text.length()) return false;
        number = value;
        return true;
    } catch (const exception&) { // not a number, or too large for int
        return false;
    }
}

int readInt(const string& prompt) {
    int number;
    while (!toInt(readLine(prompt), number)) {
        cout << "Invalid input, enter a whole number.\n";
    }
    return number;
}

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

// YYYY-MM-DD dates sort correctly as plain strings, so < compares them
string readDate(const string& prompt, const string& earliest) {
    while (true) {
        string date = readLine(prompt);
        if (!isValidDate(date)) {
            cout << "Invalid date, use a real date as YYYY-MM-DD.\n";
        } else if (date < earliest) {
            cout << "Date cannot be before the loan date (" << earliest << ").\n";
        } else return date;
    }
}

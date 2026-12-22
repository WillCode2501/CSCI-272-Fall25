// Input.h
// Functions that ask the user for a value until it is valid
#ifndef INPUT_H
#define INPUT_H

#include <string>
using namespace std;

string readLine(const string& prompt);                  // one line, closes the program when input ends
string readText(const string& prompt, bool required);   // refuses '|' and control characters
string readWord(const string& prompt);                  // readText without spaces
int readInt(const string& prompt);                      // a whole number and nothing else on the line
bool toInt(const string& text, int& number);            // false if text is not exactly one whole number
bool isValidDate(const string& date);                   // a real date written as YYYY-MM-DD
string readDate(const string& prompt, const string& earliest); // leave earliest empty for no limit

#endif

// FileStore.h
// Reads and writes the pipe-separated .txt files
#ifndef FILESTORE_H
#define FILESTORE_H

#include <string>
#include <vector>
using namespace std;

struct Record {
    int lineNumber;
    vector<string> fields;
};

// Close the program with a message that names the damaged line, before anything is overwritten
void stopOnBadLine(const string& filename, int lineNumber, const string& reason);

// Every line must have between minFields and maxFields fields
vector<Record> readRecords(const string& filename, size_t minFields, size_t maxFields);

// Write to a temporary file first, so a failed save cannot destroy the old data
void writeLines(const string& filename, const vector<string>& lines);

#endif

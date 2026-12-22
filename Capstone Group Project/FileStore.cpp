// FileStore.cpp
// Reads and writes the pipe-separated .txt files
#include "FileStore.h"
#include <iostream>
#include <fstream>
#include <cstdio> // for rename() and remove()
#include <cstdlib> // for exit()

void stopOnBadLine(const string& filename, int lineNumber, const string& reason) {
    cerr << filename << " line " << lineNumber << " is damaged: " << reason << endl;
    exit(EXIT_FAILURE);
}

vector<Record> readRecords(const string& filename, size_t minFields, size_t maxFields) {
    ifstream inFile(filename);
    if (!inFile) {
        cerr << filename << " could not be opened!" << endl;
        exit(EXIT_FAILURE);
    }

    vector<Record> records;
    string line;
    int lineNumber = 0;
    while (getline(inFile, line)) {
        lineNumber++;
        // Notepad can add an invisible marker (BOM) at the start of the file
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
        // files saved on Windows end each line with '\r', remove it so Mac/Linux read it the same
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        Record record;
        record.lineNumber = lineNumber;
        size_t start = 0, bar;
        while ((bar = line.find('|', start)) != string::npos) {
            record.fields.push_back(line.substr(start, bar - start));
            start = bar + 1;
        }
        record.fields.push_back(line.substr(start));

        if (record.fields.size() < minFields || record.fields.size() > maxFields) {
            stopOnBadLine(filename, lineNumber, "wrong number of fields");
        }
        records.push_back(record);
    }
    return records;
}

void writeLines(const string& filename, const vector<string>& lines) {
    string temporary = filename + ".tmp";
    ofstream outFile(temporary);
    for (const string& line : lines) outFile << line << '\n';
    outFile.close(); // close() also reports a full disk

    bool saved = !outFile.fail();
    if (saved && rename(temporary.c_str(), filename.c_str()) != 0) {
        // Windows does not rename over an existing file, so remove the old one first
        remove(filename.c_str());
        saved = rename(temporary.c_str(), filename.c_str()) == 0;
    }
    if (!saved) {
        cerr << "Error: " << filename << " could not be saved." << endl;
        exit(EXIT_FAILURE);
    }
}

#include <fstream>
#include <iostream>
#include <string>

class File {
public:
    std::fstream logsFile;
    std::string filename;

    File(const std::string &fname = "logs.txt") : filename(fname) {
        logsFile.open(filename, std::ios::in | std::ios::out | std::ios::app);
        if (!logsFile) {
            std::cerr << "Error opening file\n";
        }
    }

    void log(const std::string &msg) {
        if (logsFile) {
            logsFile.clear(); // clear any eof/fail flags
            logsFile.seekp(0, std::ios::end); // move write pointer to end
            logsFile << msg << "\n";
            logsFile.flush(); // optional: make sure it's written immediately
        }
    }

    std::string readFile() {
        if (!logsFile) return "Error: file not open";

        logsFile.clear();           // clear flags
        logsFile.seekg(0, std::ios::beg); // move read pointer to start

        std::string contents((std::istreambuf_iterator<char>(logsFile)),
                              std::istreambuf_iterator<char>());
        return contents;
    }

    ~File() {
        if (logsFile.is_open()) logsFile.close();
    }
};

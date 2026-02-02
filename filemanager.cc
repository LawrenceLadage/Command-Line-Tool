#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <ctime>
#include <sstream>
#include <cstdlib>
#include <deque>

namespace fs = std::filesystem;

class FileManager {
private:
    fs::path currentPath;
    std::deque<std::string> commandHistory;
    const size_t MAX_HISTORY = 100;

    void printHelp() {
        std::cout << "\n=== File Manager Commands ===\n";
        std::cout << "  ls [path]           - List files in directory\n";
        std::cout << "  cd <path>           - Change directory\n";
        std::cout << "  pwd                 - Print working directory\n";
        std::cout << "  mkdir <name>        - Create directory\n";
        std::cout << "  rmdir <name>        - Remove empty directory\n";
        std::cout << "  touch <file>        - Create empty file\n";
        std::cout << "  rm <file>           - Remove file\n";
        std::cout << "  cp <src> <dest>     - Copy file or directory\n";
        std::cout << "  mv <src> <dest>     - Move/rename file or directory\n";
        std::cout << "  cat <file>          - Display file contents\n";
        std::cout << "  find <name>         - Find files by name\n";
        std::cout << "  size <path>         - Show file/directory size\n";
        std::cout << "  tree [depth]        - Display directory tree\n";
        std::cout << "  zip <file> <items>  - Create zip archive\n";
        std::cout << "  unzip <file> [dest] - Extract zip archive\n";
        std::cout << "  tar <file> <items>  - Create tar.gz archive\n";
        std::cout << "  untar <file> [dest] - Extract tar.gz archive\n";
        std::cout << "  search [options]    - Advanced search (--size, --date, --type)\n";
        std::cout << "  history             - Show command history\n";
        std::cout << "  !<n>                - Execute command from history\n";
        std::cout << "  help                - Show this help message\n";
        std::cout << "  exit/quit           - Exit the program\n";
    }

    std::string formatFileSize(uintmax_t size) {
        const char* units[] = {"B", "KB", "MB", "GB", "TB"};
        int unitIndex = 0;
        double displaySize = static_cast<double>(size);
        
        while (displaySize >= 1024.0 && unitIndex < 4) {
            displaySize /= 1024.0;
            unitIndex++;
        }
        
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << displaySize << " " << units[unitIndex];
        return oss.str();
    }

    std::string getFileTime(const fs::file_time_type& ftime) {
        auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
            ftime - fs::file_time_type::clock::now() + std::chrono::system_clock::now());
        auto tt = std::chrono::system_clock::to_time_t(sctp);
        std::tm* tm = std::localtime(&tt);
        
        char buffer[80];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", tm);
        return std::string(buffer);
    }

public:
    FileManager() : currentPath(fs::current_path()) {}

    void run() {
        std::cout << "File Manager\n";
        std::cout << "Type 'help' for available commands\n";
        
        std::string input;
        while (true) {
            std::cout << currentPath.string() << " > ";
            std::getline(std::cin, input);
            
            if (input.empty()) continue;
            
            // Add to history
            addToHistory(input);
            
            std::vector<std::string> tokens = parseCommand(input);
            if (tokens.empty()) continue;
            
            std::string cmd = tokens[0];
            
            // Handle history command execution (!n)
            if (cmd[0] == '!' && cmd.length() > 1) {
                try {
                    int histIndex = std::stoi(cmd.substr(1));
                    if (histIndex > 0 && histIndex <= static_cast<int>(commandHistory.size())) {
                        input = commandHistory[histIndex - 1];
                        std::cout << "Executing: " << input << "\n";
                        tokens = parseCommand(input);
                        cmd = tokens[0];
                    } else {
                        std::cerr << "Error: Invalid history index\n";
                        continue;
                    }
                } catch (...) {
                    std::cerr << "Error: Invalid history command\n";
                    continue;
                }
            }
            
            if (cmd == "exit" || cmd == "quit") {
                std::cout << "Goodbye!\n";
                break;
            } else if (cmd == "help") {
                printHelp();
            } else if (cmd == "history") {
                showHistory();
            } else if (cmd == "ls") {
                listFiles(tokens.size() > 1 ? tokens[1] : ".");
            } else if (cmd == "cd") {
                if (tokens.size() < 2) {
                    std::cerr << "Error: cd requires a path\n";
                } else {
                    changeDirectory(tokens[1]);
                }
            } else if (cmd == "pwd") {
                std::cout << currentPath.string() << "\n";
            } else if (cmd == "mkdir") {
                if (tokens.size() < 2) {
                    std::cerr << "Error: mkdir requires a directory name\n";
                } else {
                    makeDirectory(tokens[1]);
                }
            } else if (cmd == "rmdir") {
                if (tokens.size() < 2) {
                    std::cerr << "Error: rmdir requires a directory name\n";
                } else {
                    removeDirectory(tokens[1]);
                }
            } else if (cmd == "touch") {
                if (tokens.size() < 2) {
                    std::cerr << "Error: touch requires a file name\n";
                } else {
                    createFile(tokens[1]);
                }
            } else if (cmd == "rm") {
                if (tokens.size() < 2) {
                    std::cerr << "Error: rm requires a file name\n";
                } else {
                    removeFile(tokens[1]);
                }
            } else if (cmd == "cp") {
                if (tokens.size() < 3) {
                    std::cerr << "Error: cp requires source and destination\n";
                } else {
                    copyPath(tokens[1], tokens[2]);
                }
            } else if (cmd == "mv") {
                if (tokens.size() < 3) {
                    std::cerr << "Error: mv requires source and destination\n";
                } else {
                    movePath(tokens[1], tokens[2]);
                }
            } else if (cmd == "cat") {
                if (tokens.size() < 2) {
                    std::cerr << "Error: cat requires a file name\n";
                } else {
                    displayFile(tokens[1]);
                }
            } else if (cmd == "find") {
                if (tokens.size() < 2) {
                    std::cerr << "Error: find requires a search term\n";
                } else {
                    findFiles(tokens[1]);
                }
            } else if (cmd == "size") {
                if (tokens.size() < 2) {
                    std::cerr << "Error: size requires a path\n";
                } else {
                    showSize(tokens[1]);
                }
            } else if (cmd == "tree") {
                int depth = tokens.size() > 1 ? std::stoi(tokens[1]) : 3;
                displayTree(currentPath, 0, depth);
            } else if (cmd == "zip") {
                if (tokens.size() < 3) {
                    std::cerr << "Error: zip requires archive name and items\n";
                } else {
                    std::vector<std::string> items(tokens.begin() + 2, tokens.end());
                    createZip(tokens[1], items);
                }
            } else if (cmd == "unzip") {
                if (tokens.size() < 2) {
                    std::cerr << "Error: unzip requires archive name\n";
                } else {
                    std::string dest = tokens.size() > 2 ? tokens[2] : ".";
                    extractZip(tokens[1], dest);
                }
            } else if (cmd == "tar") {
                if (tokens.size() < 3) {
                    std::cerr << "Error: tar requires archive name and items\n";
                } else {
                    std::vector<std::string> items(tokens.begin() + 2, tokens.end());
                    createTar(tokens[1], items);
                }
            } else if (cmd == "untar") {
                if (tokens.size() < 2) {
                    std::cerr << "Error: untar requires archive name\n";
                } else {
                    std::string dest = tokens.size() > 2 ? tokens[2] : ".";
                    extractTar(tokens[1], dest);
                }
            } else if (cmd == "search") {
                advancedSearch(tokens);
            } else {
                std::cerr << "Unknown command: " << cmd << "\n";
                std::cerr << "Type 'help' for available commands\n";
            }
        }
    }

private:
    std::vector<std::string> parseCommand(const std::string& input) {
        std::vector<std::string> tokens;
        std::string token;
        bool inQuotes = false;
        
        for (char c : input) {
            if (c == '"') {
                inQuotes = !inQuotes;
            } else if (c == ' ' && !inQuotes) {
                if (!token.empty()) {
                    tokens.push_back(token);
                    token.clear();
                }
            } else {
                token += c;
            }
        }
        
        if (!token.empty()) {
            tokens.push_back(token);
        }
        
        return tokens;
    }

    void listFiles(const std::string& path) {
        try {
            fs::path targetPath = currentPath / path;
            
            if (!fs::exists(targetPath)) {
                std::cerr << "Error: Path does not exist\n";
                return;
            }
            
            if (!fs::is_directory(targetPath)) {
                std::cerr << "Error: Not a directory\n";
                return;
            }
            
            std::vector<fs::directory_entry> entries;
            for (const auto& entry : fs::directory_iterator(targetPath)) {
                entries.push_back(entry);
            }
            
            std::sort(entries.begin(), entries.end(), 
                [](const fs::directory_entry& a, const fs::directory_entry& b) {
                    return a.path().filename() < b.path().filename();
                });
            
            std::cout << "\nTotal entries: " << entries.size() << "\n\n";
            std::cout << std::left << std::setw(30) << "Name" 
                      << std::setw(12) << "Size" 
                      << std::setw(20) << "Modified" 
                      << "Type\n";
            std::cout << std::string(80, '-') << "\n";
            
            for (const auto& entry : entries) {
                std::string name = entry.path().filename().string();
                std::string size = "-";
                std::string type = fs::is_directory(entry) ? "DIR" : "FILE";
                
                if (fs::is_regular_file(entry)) {
                    size = formatFileSize(fs::file_size(entry));
                }
                
                std::string modified = getFileTime(fs::last_write_time(entry));
                
                std::cout << std::left << std::setw(30) << name
                          << std::setw(12) << size
                          << std::setw(20) << modified
                          << type << "\n";
            }
            std::cout << "\n";
            
        } catch (const fs::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void changeDirectory(const std::string& path) {
        try {
            fs::path newPath;
            
            if (path == "..") {
                newPath = currentPath.parent_path();
            } else if (path == "~") {
                newPath = fs::path(getenv("HOME"));
            } else if (path[0] == '/') {
                newPath = fs::path(path);
            } else {
                newPath = currentPath / path;
            }
            
            if (!fs::exists(newPath)) {
                std::cerr << "Error: Directory does not exist\n";
                return;
            }
            
            if (!fs::is_directory(newPath)) {
                std::cerr << "Error: Not a directory\n";
                return;
            }
            
            currentPath = fs::canonical(newPath);
            
        } catch (const fs::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void makeDirectory(const std::string& name) {
        try {
            fs::path newDir = currentPath / name;
            
            if (fs::exists(newDir)) {
                std::cerr << "Error: Directory already exists\n";
                return;
            }
            
            fs::create_directory(newDir);
            std::cout << "Directory created: " << name << "\n";
            
        } catch (const fs::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void removeDirectory(const std::string& name) {
        try {
            fs::path dirPath = currentPath / name;
            
            if (!fs::exists(dirPath)) {
                std::cerr << "Error: Directory does not exist\n";
                return;
            }
            
            if (!fs::is_directory(dirPath)) {
                std::cerr << "Error: Not a directory\n";
                return;
            }
            
            if (!fs::is_empty(dirPath)) {
                std::cerr << "Error: Directory is not empty\n";
                return;
            }
            
            fs::remove(dirPath);
            std::cout << "Directory removed: " << name << "\n";
            
        } catch (const fs::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void createFile(const std::string& name) {
        try {
            fs::path filePath = currentPath / name;
            
            if (fs::exists(filePath)) {
                std::cout << "File already exists, updating timestamp\n";
                fs::last_write_time(filePath, fs::file_time_type::clock::now());
            } else {
                std::ofstream file(filePath);
                file.close();
                std::cout << "File created: " << name << "\n";
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void removeFile(const std::string& name) {
        try {
            fs::path filePath = currentPath / name;
            
            if (!fs::exists(filePath)) {
                std::cerr << "Error: File does not exist\n";
                return;
            }
            
            if (fs::is_directory(filePath)) {
                std::cerr << "Error: This is a directory, use rmdir instead\n";
                return;
            }
            
            fs::remove(filePath);
            std::cout << "File removed: " << name << "\n";
            
        } catch (const fs::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void copyPath(const std::string& source, const std::string& dest) {
        try {
            fs::path srcPath = currentPath / source;
            fs::path destPath = currentPath / dest;
            
            if (!fs::exists(srcPath)) {
                std::cerr << "Error: Source does not exist\n";
                return;
            }
            
            if (fs::is_directory(srcPath)) {
                fs::copy(srcPath, destPath, 
                    fs::copy_options::recursive | fs::copy_options::overwrite_existing);
                std::cout << "Directory copied\n";
            } else {
                fs::copy_file(srcPath, destPath, fs::copy_options::overwrite_existing);
                std::cout << "File copied\n";
            }
            
        } catch (const fs::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void movePath(const std::string& source, const std::string& dest) {
        try {
            fs::path srcPath = currentPath / source;
            fs::path destPath = currentPath / dest;
            
            if (!fs::exists(srcPath)) {
                std::cerr << "Error: Source does not exist\n";
                return;
            }
            
            fs::rename(srcPath, destPath);
            std::cout << "Moved/renamed successfully\n";
            
        } catch (const fs::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void displayFile(const std::string& name) {
        try {
            fs::path filePath = currentPath / name;
            
            if (!fs::exists(filePath)) {
                std::cerr << "Error: File does not exist\n";
                return;
            }
            
            if (!fs::is_regular_file(filePath)) {
                std::cerr << "Error: Not a regular file\n";
                return;
            }
            
            std::ifstream file(filePath);
            if (!file.is_open()) {
                std::cerr << "Error: Cannot open file\n";
                return;
            }
            
            std::string line;
            std::cout << "\n--- " << name << " ---\n";
            while (std::getline(file, line)) {
                std::cout << line << "\n";
            }
            std::cout << "--- End of file ---\n\n";
            
            file.close();
            
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void findFiles(const std::string& searchTerm) {
        try {
            std::cout << "Searching for: " << searchTerm << "\n\n";
            int count = 0;
            
            for (const auto& entry : fs::recursive_directory_iterator(currentPath)) {
                std::string filename = entry.path().filename().string();
                
                if (filename.find(searchTerm) != std::string::npos) {
                    std::cout << entry.path().string() << "\n";
                    count++;
                }
            }
            
            std::cout << "\nFound " << count << " matches\n";
            
        } catch (const fs::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void showSize(const std::string& path) {
        try {
            fs::path targetPath = currentPath / path;
            
            if (!fs::exists(targetPath)) {
                std::cerr << "Error: Path does not exist\n";
                return;
            }
            
            uintmax_t totalSize = 0;
            
            if (fs::is_directory(targetPath)) {
                for (const auto& entry : fs::recursive_directory_iterator(targetPath)) {
                    if (fs::is_regular_file(entry)) {
                        totalSize += fs::file_size(entry);
                    }
                }
            } else {
                totalSize = fs::file_size(targetPath);
            }
            
            std::cout << "Size: " << formatFileSize(totalSize) << "\n";
            
        } catch (const fs::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void displayTree(const fs::path& path, int level, int maxDepth, const std::string& prefix = "") {
        if (level > maxDepth) return;
        
        try {
            std::vector<fs::directory_entry> entries;
            for (const auto& entry : fs::directory_iterator(path)) {
                entries.push_back(entry);
            }
            
            std::sort(entries.begin(), entries.end(),
                [](const fs::directory_entry& a, const fs::directory_entry& b) {
                    return a.path().filename() < b.path().filename();
                });
            
            for (size_t i = 0; i < entries.size(); ++i) {
                const auto& entry = entries[i];
                bool isLast = (i == entries.size() - 1);
                
                std::cout << prefix;
                std::cout << (isLast ? "└── " : "├── ");
                std::cout << entry.path().filename().string();
                
                if (fs::is_directory(entry)) {
                    std::cout << "/\n";
                    std::string newPrefix = prefix + (isLast ? "    " : "│   ");
                    displayTree(entry.path(), level + 1, maxDepth, newPrefix);
                } else {
                    std::cout << "\n";
                }
            }
            
        } catch (const fs::filesystem_error& e) {
            std::cerr << prefix << "Error: " << e.what() << "\n";
        }
    }

    // Command History Functions
    void addToHistory(const std::string& command) {
        if (command.empty() || command == "history") return;
        
        commandHistory.push_back(command);
        if (commandHistory.size() > MAX_HISTORY) {
            commandHistory.pop_front();
        }
    }

    void showHistory() {
        if (commandHistory.empty()) {
            std::cout << "No command history\n";
            return;
        }
        
        std::cout << "\n=== Command History ===\n";
        for (size_t i = 0; i < commandHistory.size(); ++i) {
            std::cout << std::setw(4) << (i + 1) << "  " << commandHistory[i] << "\n";
        }
        std::cout << "\nUse !<number> to execute a command from history\n\n";
    }

    // Archive Functions
    void createZip(const std::string& archiveName, const std::vector<std::string>& items) {
        try {
            std::string cmd = "cd " + currentPath.string() + " && zip -r ";
            cmd += archiveName;
            if (archiveName.find(".zip") == std::string::npos) {
                cmd += ".zip";
            }
            
            for (const auto& item : items) {
                cmd += " \"" + item + "\"";
            }
            
            cmd += " 2>&1";
            
            int result = system(cmd.c_str());
            
            if (result == 0) {
                std::cout << "Archive created successfully\n";
            } else {
                std::cerr << "Error creating archive. Make sure 'zip' is installed.\n";
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void extractZip(const std::string& archiveName, const std::string& destination) {
        try {
            fs::path archivePath = currentPath / archiveName;
            fs::path destPath = currentPath / destination;
            
            if (!fs::exists(archivePath)) {
                std::cerr << "Error: Archive does not exist\n";
                return;
            }
            
            if (!fs::exists(destPath)) {
                fs::create_directories(destPath);
            }
            
            std::string cmd = "unzip -o \"" + archivePath.string() + "\" -d \"" + destPath.string() + "\" 2>&1";
            
            int result = system(cmd.c_str());
            
            if (result == 0) {
                std::cout << "Archive extracted successfully\n";
            } else {
                std::cerr << "Error extracting archive. Make sure 'unzip' is installed.\n";
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void createTar(const std::string& archiveName, const std::vector<std::string>& items) {
        try {
            std::string cmd = "cd " + currentPath.string() + " && tar -czf ";
            cmd += archiveName;
            if (archiveName.find(".tar.gz") == std::string::npos && 
                archiveName.find(".tgz") == std::string::npos) {
                cmd += ".tar.gz";
            }
            
            for (const auto& item : items) {
                cmd += " \"" + item + "\"";
            }
            
            cmd += " 2>&1";
            
            int result = system(cmd.c_str());
            
            if (result == 0) {
                std::cout << "Tar archive created successfully\n";
            } else {
                std::cerr << "Error creating tar archive. Make sure 'tar' is installed.\n";
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void extractTar(const std::string& archiveName, const std::string& destination) {
        try {
            fs::path archivePath = currentPath / archiveName;
            fs::path destPath = currentPath / destination;
            
            if (!fs::exists(archivePath)) {
                std::cerr << "Error: Archive does not exist\n";
                return;
            }
            
            if (!fs::exists(destPath)) {
                fs::create_directories(destPath);
            }
            
            std::string cmd = "tar -xzf \"" + archivePath.string() + "\" -C \"" + destPath.string() + "\" 2>&1";
            
            int result = system(cmd.c_str());
            
            if (result == 0) {
                std::cout << "Tar archive extracted successfully\n";
            } else {
                std::cerr << "Error extracting tar archive. Make sure 'tar' is installed.\n";
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    // Advanced Search Functions
    bool matchesPattern(const std::string& filename, const std::string& pattern) {
        // Simple wildcard matching (* and ?)
        size_t patIdx = 0, fileIdx = 0;
        size_t starIdx = std::string::npos, matchIdx = 0;
        
        while (fileIdx < filename.length()) {
            if (patIdx < pattern.length() && (pattern[patIdx] == '?' || 
                pattern[patIdx] == filename[fileIdx])) {
                patIdx++;
                fileIdx++;
            } else if (patIdx < pattern.length() && pattern[patIdx] == '*') {
                starIdx = patIdx;
                matchIdx = fileIdx;
                patIdx++;
            } else if (starIdx != std::string::npos) {
                patIdx = starIdx + 1;
                matchIdx++;
                fileIdx = matchIdx;
            } else {
                return false;
            }
        }
        
        while (patIdx < pattern.length() && pattern[patIdx] == '*') {
            patIdx++;
        }
        
        return patIdx == pattern.length();
    }

    uintmax_t parseSize(const std::string& sizeStr) {
        std::string numStr;
        char unit = 'B';
        
        for (char c : sizeStr) {
            if (std::isdigit(c) || c == '.') {
                numStr += c;
            } else {
                unit = std::toupper(c);
                break;
            }
        }
        
        double value = std::stod(numStr);
        
        switch (unit) {
            case 'K': value *= 1024; break;
            case 'M': value *= 1024 * 1024; break;
            case 'G': value *= 1024 * 1024 * 1024; break;
            case 'T': value *= 1024ULL * 1024 * 1024 * 1024; break;
        }
        
        return static_cast<uintmax_t>(value);
    }

    void advancedSearch(const std::vector<std::string>& tokens) {
        try {
            // Parse search options
            std::string namePattern = "*";
            uintmax_t minSize = 0, maxSize = UINTMAX_MAX;
            int minDays = -1, maxDays = -1;
            char fileType = 'a'; // a=all, f=file, d=directory
            
            for (size_t i = 1; i < tokens.size(); i++) {
                if (tokens[i] == "--name" && i + 1 < tokens.size()) {
                    namePattern = tokens[++i];
                    // Remove quotes if present
                    if (namePattern.front() == '\'' || namePattern.front() == '"') {
                        namePattern = namePattern.substr(1, namePattern.length() - 2);
                    }
                } else if (tokens[i] == "--size" && i + 1 < tokens.size()) {
                    std::string sizeSpec = tokens[++i];
                    if (sizeSpec[0] == '+') {
                        minSize = parseSize(sizeSpec.substr(1));
                    } else if (sizeSpec[0] == '-') {
                        maxSize = parseSize(sizeSpec.substr(1));
                    }
                } else if (tokens[i] == "--date" && i + 1 < tokens.size()) {
                    std::string dateSpec = tokens[++i];
                    int days = std::stoi(dateSpec.substr(1, dateSpec.length() - 2));
                    if (dateSpec[0] == '+') {
                        maxDays = days;
                    } else if (dateSpec[0] == '-') {
                        minDays = days;
                    }
                } else if (tokens[i] == "--type" && i + 1 < tokens.size()) {
                    fileType = tokens[++i][0];
                }
            }
            
            std::cout << "Searching...\n\n";
            int count = 0;
            auto now = fs::file_time_type::clock::now();
            
            for (const auto& entry : fs::recursive_directory_iterator(currentPath)) {
                try {
                    // Check file type
                    if (fileType == 'f' && !fs::is_regular_file(entry)) continue;
                    if (fileType == 'd' && !fs::is_directory(entry)) continue;
                    
                    // Check name pattern
                    std::string filename = entry.path().filename().string();
                    if (!matchesPattern(filename, namePattern)) continue;
                    
                    // Check size (only for files)
                    if (fs::is_regular_file(entry)) {
                        uintmax_t size = fs::file_size(entry);
                        if (size < minSize || size > maxSize) continue;
                    }
                    
                    // Check date
                    if (minDays >= 0 || maxDays >= 0) {
                        auto ftime = fs::last_write_time(entry);
                        auto duration = std::chrono::duration_cast<std::chrono::hours>(now - ftime);
                        int days = duration.count() / 24;
                        
                        if (minDays >= 0 && days < minDays) continue;
                        if (maxDays >= 0 && days > maxDays) continue;
                    }
                    
                    // Match found
                    std::cout << entry.path().string();
                    if (fs::is_regular_file(entry)) {
                        std::cout << " (" << formatFileSize(fs::file_size(entry)) << ")";
                    }
                    std::cout << "\n";
                    count++;
                    
                } catch (const fs::filesystem_error&) {
                    // Skip files we can't access
                    continue;
                }
            }
            
            std::cout << "\nFound " << count << " matches\n";
            
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }
};

int main() {
    FileManager fm;
    fm.run();
    return 0;
}
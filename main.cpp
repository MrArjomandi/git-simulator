#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <ctime>
#include <iomanip>
#include <cctype>
#include <limits>

using namespace std;

// ============================================================
// 1) File-system classes
// ============================================================

class File {
public:
    string name;
    vector<string> lines;

    File() {}

    File(const string& fileName) {
        name = fileName;
    }
};

class Directory {
public:
    string name;
    vector<File> files;
    vector<Directory> directories;

    Directory() {
        name = "";
    }

    Directory(const string& directoryName) {
        name = directoryName;
    }

    int findFileIndex(const string& fileName) const {
        for (int i = 0; i < (int)files.size(); i++) {
            if (files[i].name == fileName) {
                return i;
            }
        }
        return -1;
    }

    int findDirectoryIndex(const string& directoryName) const {
        for (int i = 0; i < (int)directories.size(); i++) {
            if (directories[i].name == directoryName) {
                return i;
            }
        }
        return -1;
    }
};

class FileSnapshot {
public:
    string path;
    vector<string> lines;

    FileSnapshot() {}

    FileSnapshot(const string& filePath, const vector<string>& fileLines) {
        path = filePath;
        lines = fileLines;
    }
};

class FileSystem {
private:
    Directory root;
    vector<string> currentPath;

    Directory* getDirectoryPointer(const vector<string>& path) {
        Directory* current = &root;
        for (int i = 0; i < (int)path.size(); i++) {
            int index = current->findDirectoryIndex(path[i]);
            if (index == -1) {
                return NULL;
            }
            current = &current->directories[index];
        }
        return current;
    }

    const Directory* getDirectoryPointer(const vector<string>& path) const {
        const Directory* current = &root;
        for (int i = 0; i < (int)path.size(); i++) {
            int index = current->findDirectoryIndex(path[i]);
            if (index == -1) {
                return NULL;
            }
            current = &current->directories[index];
        }
        return current;
    }

    bool directoryContainsAnyFile(const Directory& directory) const {
        if (!directory.files.empty()) {
            return true;
        }
        for (int i = 0; i < (int)directory.directories.size(); i++) {
            if (directoryContainsAnyFile(directory.directories[i])) {
                return true;
            }
        }
        return false;
    }

    bool isCurrentDirectoryOrChild(const vector<string>& path) const {
        if (path.size() > currentPath.size()) {
            return false;
        }
        for (int i = 0; i < (int)path.size(); i++) {
            if (path[i] != currentPath[i]) {
                return false;
            }
        }
        return true;
    }

    void collectRecursive(const Directory& directory,
                          const string& relativePrefix,
                          vector<FileSnapshot>& result) const {
        for (int i = 0; i < (int)directory.files.size(); i++) {
            string filePath = relativePrefix;
            if (filePath != "") {
                filePath += "/";
            }
            filePath += directory.files[i].name;
            result.push_back(FileSnapshot(filePath, directory.files[i].lines));
        }

        for (int i = 0; i < (int)directory.directories.size(); i++) {
            string nextPrefix = relativePrefix;
            if (nextPrefix != "") {
                nextPrefix += "/";
            }
            nextPrefix += directory.directories[i].name;
            collectRecursive(directory.directories[i], nextPrefix, result);
        }
    }

public:
    FileSystem() : root("") {
        currentPath.clear();
    }

    static bool isValidName(const string& name) {
        if (name == "" || name == "." || name == "..") {
            return false;
        }

        for (int i = 0; i < (int)name.size(); i++) {
            char ch = name[i];
            bool valid = (ch >= 'a' && ch <= 'z') ||
                         (ch >= 'A' && ch <= 'Z') ||
                         (ch >= '0' && ch <= '9') ||
                         ch == '.' || ch == '-' || ch == '_';
            if (!valid) {
                return false;
            }
        }
        return true;
    }

    static vector<string> splitPath(const string& path) {
        vector<string> parts;
        string current = "";

        for (int i = 0; i < (int)path.size(); i++) {
            if (path[i] == '/') {
                if (current != "") {
                    parts.push_back(current);
                    current = "";
                }
            } else {
                current += path[i];
            }
        }

        if (current != "") {
            parts.push_back(current);
        }
        return parts;
    }

    static string joinPath(const vector<string>& parts) {
        if (parts.size() == 0) {
            return "/";
        }

        string result = "";
        for (int i = 0; i < (int)parts.size(); i++) {
            result += "/" + parts[i];
        }
        return result;
    }

    const vector<string>& getCurrentPathParts() const {
        return currentPath;
    }

    bool pathContainsCurrentDirectory(const vector<string>& path) const {
        if (path.size() > currentPath.size()) {
            return false;
        }
        for (int i = 0; i < (int)path.size(); i++) {
            if (path[i] != currentPath[i]) {
                return false;
            }
        }
        return true;
    }

    string getCurrentPath() const {
        return joinPath(currentPath);
    }

    vector<string> resolveDirectoryAddress(const string& address) const {
        vector<string> result;
        if (address.size() > 0 && address[0] == '/') {
            result.clear();
        } else {
            result = currentPath;
        }

        vector<string> parts = splitPath(address);
        for (int i = 0; i < (int)parts.size(); i++) {
            if (parts[i] == ".") {
                continue;
            }

            if (parts[i] == "..") {
                if (result.size() > 0) {
                    result.pop_back();
                }
                continue;
            }

            if (!isValidName(parts[i])) {
                throw runtime_error("invalid directory path");
            }

            result.push_back(parts[i]);
            if (getDirectoryPointer(result) == NULL) {
                throw runtime_error("directory does not exist: " + address);
            }
        }

        if (getDirectoryPointer(result) == NULL) {
            throw runtime_error("directory does not exist: " + address);
        }
        return result;
    }

    void changeDirectory(const string& address) {
        currentPath = resolveDirectoryAddress(address);
    }

    void makeDirectory(const string& name) {
        if (!isValidName(name)) {
            throw runtime_error("invalid directory name");
        }

        Directory* current = getDirectoryPointer(currentPath);
        if (current == NULL) {
            throw runtime_error("current directory does not exist");
        }

        if (current->findDirectoryIndex(name) != -1 || current->findFileIndex(name) != -1) {
            throw runtime_error("a file or directory with this name already exists");
        }

        current->directories.push_back(Directory(name));
    }

    void touchFile(const string& name) {
        if (!isValidName(name)) {
            throw runtime_error("invalid file name");
        }

        Directory* current = getDirectoryPointer(currentPath);
        if (current == NULL) {
            throw runtime_error("current directory does not exist");
        }

        if (current->findDirectoryIndex(name) != -1) {
            throw runtime_error("a directory with this name already exists");
        }

        // touch on an existing file keeps its content unchanged.
        if (current->findFileIndex(name) != -1) {
            return;
        }

        current->files.push_back(File(name));
    }

    void writeFile(const string& name, const string& text) {
        if (!isValidName(name)) {
            throw runtime_error("invalid file name");
        }

        Directory* current = getDirectoryPointer(currentPath);
        if (current == NULL) {
            throw runtime_error("current directory does not exist");
        }

        if (current->findDirectoryIndex(name) != -1) {
            throw runtime_error("a directory with this name already exists");
        }

        int index = current->findFileIndex(name);
        if (index == -1) {
            current->files.push_back(File(name));
            index = (int)current->files.size() - 1;
        }

        current->files[index].lines.clear();
        current->files[index].lines.push_back(text);
    }

    void appendFile(const string& name, const string& text) {
        if (!isValidName(name)) {
            throw runtime_error("invalid file name");
        }

        Directory* current = getDirectoryPointer(currentPath);
        if (current == NULL) {
            throw runtime_error("current directory does not exist");
        }

        if (current->findDirectoryIndex(name) != -1) {
            throw runtime_error("a directory with this name already exists");
        }

        int index = current->findFileIndex(name);
        if (index == -1) {
            current->files.push_back(File(name));
            index = (int)current->files.size() - 1;
        }

        current->files[index].lines.push_back(text);
    }

    vector<string> readFile(const string& name) const {
        if (!isValidName(name)) {
            throw runtime_error("invalid file name");
        }

        const Directory* current = getDirectoryPointer(currentPath);
        if (current == NULL) {
            throw runtime_error("current directory does not exist");
        }

        int index = current->findFileIndex(name);
        if (index == -1) {
            if (current->findDirectoryIndex(name) != -1) {
                throw runtime_error("the specified name is a directory");
            }
            throw runtime_error("file does not exist: " + name);
        }
        return current->files[index].lines;
    }

    void removeFile(const string& name) {
        if (!isValidName(name)) {
            throw runtime_error("invalid file name");
        }

        Directory* current = getDirectoryPointer(currentPath);
        if (current == NULL) {
            throw runtime_error("current directory does not exist");
        }

        int index = current->findFileIndex(name);
        if (index == -1) {
            if (current->findDirectoryIndex(name) != -1) {
                throw runtime_error("rm only removes files, not directories");
            }
            throw runtime_error("file does not exist: " + name);
        }

        current->files.erase(current->files.begin() + index);
    }

    bool fileExistsAbsolute(const vector<string>& absoluteParts) const {
        if (absoluteParts.size() == 0) {
            return false;
        }

        vector<string> directoryParts;
        for (int i = 0; i < (int)absoluteParts.size() - 1; i++) {
            directoryParts.push_back(absoluteParts[i]);
        }

        const Directory* parent = getDirectoryPointer(directoryParts);
        if (parent == NULL) {
            return false;
        }
        return parent->findFileIndex(absoluteParts[absoluteParts.size() - 1]) != -1;
    }

    vector<string> readFileAbsolute(const vector<string>& absoluteParts) const {
        if (absoluteParts.size() == 0) {
            throw runtime_error("invalid file path");
        }

        vector<string> directoryParts;
        for (int i = 0; i < (int)absoluteParts.size() - 1; i++) {
            directoryParts.push_back(absoluteParts[i]);
        }

        const Directory* parent = getDirectoryPointer(directoryParts);
        if (parent == NULL) {
            throw runtime_error("file does not exist");
        }

        int index = parent->findFileIndex(absoluteParts[absoluteParts.size() - 1]);
        if (index == -1) {
            throw runtime_error("file does not exist");
        }
        return parent->files[index].lines;
    }

    void setFileAbsolute(const vector<string>& absoluteParts, const vector<string>& lines) {
        if (absoluteParts.size() == 0) {
            throw runtime_error("invalid file path");
        }

        vector<string> directoryParts;
        for (int i = 0; i < (int)absoluteParts.size() - 1; i++) {
            directoryParts.push_back(absoluteParts[i]);
        }

        // Parent directories are created when restoring a snapshot if needed.
        Directory* parent = &root;
        for (int i = 0; i < (int)directoryParts.size(); i++) {
            int index = parent->findDirectoryIndex(directoryParts[i]);
            if (index == -1) {
                if (parent->findFileIndex(directoryParts[i]) != -1) {
                    throw runtime_error("cannot restore file because a parent path is a file");
                }
                parent->directories.push_back(Directory(directoryParts[i]));
                index = (int)parent->directories.size() - 1;
            }
            parent = &parent->directories[index];
        }

        string fileName = absoluteParts[absoluteParts.size() - 1];
        int sameNameDirectory = parent->findDirectoryIndex(fileName);
        if (sameNameDirectory != -1) {
            Directory& conflictingDirectory = parent->directories[sameNameDirectory];
            vector<string> conflictingDirectoryPath = directoryParts;
            conflictingDirectoryPath.push_back(fileName);

            if (isCurrentDirectoryOrChild(conflictingDirectoryPath)) {
                throw runtime_error("cannot replace the current working directory with a file");
            }
            if (directoryContainsAnyFile(conflictingDirectory)) {
                throw runtime_error("cannot restore file because a directory contains files with the same path");
            }

            // Empty directories are not part of a commit snapshot. Remove the
            // empty directory tree so a file can occupy the same path.
            parent->directories.erase(parent->directories.begin() + sameNameDirectory);
        }

        int fileIndex = parent->findFileIndex(fileName);
        if (fileIndex == -1) {
            parent->files.push_back(File(fileName));
            fileIndex = (int)parent->files.size() - 1;
        }
        parent->files[fileIndex].lines = lines;
    }

    void removeFileAbsolute(const vector<string>& absoluteParts) {
        if (absoluteParts.size() == 0) {
            return;
        }

        vector<string> directoryParts;
        for (int i = 0; i < (int)absoluteParts.size() - 1; i++) {
            directoryParts.push_back(absoluteParts[i]);
        }

        Directory* parent = getDirectoryPointer(directoryParts);
        if (parent == NULL) {
            return;
        }

        int index = parent->findFileIndex(absoluteParts[absoluteParts.size() - 1]);
        if (index != -1) {
            parent->files.erase(parent->files.begin() + index);
        }
    }

    vector<string> listCurrentDirectory() const {
        vector<string> names;
        const Directory* current = getDirectoryPointer(currentPath);
        if (current == NULL) {
            throw runtime_error("current directory does not exist");
        }

        for (int i = 0; i < (int)current->files.size(); i++) {
            names.push_back(current->files[i].name);
        }
        for (int i = 0; i < (int)current->directories.size(); i++) {
            names.push_back(current->directories[i].name);
        }
        sort(names.begin(), names.end());
        return names;
    }

    vector<FileSnapshot> collectFilesUnder(const vector<string>& directoryParts,
                                           const string& relativePrefix) const {
        const Directory* directory = getDirectoryPointer(directoryParts);
        if (directory == NULL) {
            throw runtime_error("directory does not exist");
        }

        vector<FileSnapshot> result;
        collectRecursive(*directory, relativePrefix, result);
        sort(result.begin(), result.end(), snapshotPathLess);
        return result;
    }

    static bool snapshotPathLess(const FileSnapshot& first, const FileSnapshot& second) {
        return first.path < second.path;
    }
};

// ============================================================
// 2) Git data classes
// ============================================================

class Commit {
public:
    int id;
    int parent1;
    int parent2;
    string message;
    string authorName;
    string authorEmail;
    time_t timestamp;
    vector<FileSnapshot> snapshot;

    Commit() {
        id = 0;
        parent1 = 0;
        parent2 = 0;
        timestamp = 0;
    }
};

class Branch {
public:
    string name;
    int commitId;

    Branch() {
        commitId = 0;
    }

    Branch(const string& branchName, int id) {
        name = branchName;
        commitId = id;
    }
};

class Repository {
public:
    string rootPath;
    vector<FileSnapshot> staging;
    vector<Commit> commits;
    vector<Branch> branches;

    string currentBranch;
    bool detached;
    int detachedCommitId;
    int nextCommitId;

    bool mergeInProgress;
    string mergeTargetBranch;
    string mergeCurrentBranch;
    int mergeParentId;
    vector<string> unresolvedConflicts;

    Repository() {
        detached = false;
        detachedCommitId = 0;
        nextCommitId = 1;
        mergeInProgress = false;
        mergeParentId = 0;
    }

    int findBranchIndex(const string& branchName) const {
        for (int i = 0; i < (int)branches.size(); i++) {
            if (branches[i].name == branchName) {
                return i;
            }
        }
        return -1;
    }

    int findCommitIndex(int commitId) const {
        for (int i = 0; i < (int)commits.size(); i++) {
            if (commits[i].id == commitId) {
                return i;
            }
        }
        return -1;
    }

    int getHeadId() const {
        if (detached) {
            return detachedCommitId;
        }
        int index = findBranchIndex(currentBranch);
        if (index == -1) {
            return 0;
        }
        return branches[index].commitId;
    }
};

class StatusInfo {
public:
    vector<string> stagedNew;
    vector<string> stagedModified;
    vector<string> stagedDeleted;
    vector<string> modifiedNotStaged;
    vector<string> deletedNotStaged;
    vector<string> untracked;

    bool hasStagedChanges() const {
        return stagedNew.size() > 0 || stagedModified.size() > 0 || stagedDeleted.size() > 0;
    }

    bool hasModifiedChanges() const {
        return modifiedNotStaged.size() > 0 || deletedNotStaged.size() > 0;
    }

    bool isDirtyForCheckoutOrMerge() const {
        return hasStagedChanges() || hasModifiedChanges();
    }
};

// ============================================================
// 3) Snapshot helper functions
// ============================================================

int findSnapshotIndex(const vector<FileSnapshot>& snapshot, const string& path) {
    for (int i = 0; i < (int)snapshot.size(); i++) {
        if (snapshot[i].path == path) {
            return i;
        }
    }
    return -1;
}

bool snapshotContains(const vector<FileSnapshot>& snapshot, const string& path) {
    return findSnapshotIndex(snapshot, path) != -1;
}

vector<string> getSnapshotLines(const vector<FileSnapshot>& snapshot, const string& path) {
    int index = findSnapshotIndex(snapshot, path);
    if (index == -1) {
        return vector<string>();
    }
    return snapshot[index].lines;
}

void setSnapshotFile(vector<FileSnapshot>& snapshot,
                     const string& path,
                     const vector<string>& lines) {
    int index = findSnapshotIndex(snapshot, path);
    if (index == -1) {
        snapshot.push_back(FileSnapshot(path, lines));
    } else {
        snapshot[index].lines = lines;
    }
    sort(snapshot.begin(), snapshot.end(), FileSystem::snapshotPathLess);
}

void removeSnapshotFile(vector<FileSnapshot>& snapshot, const string& path) {
    int index = findSnapshotIndex(snapshot, path);
    if (index != -1) {
        snapshot.erase(snapshot.begin() + index);
    }
}

bool snapshotsEqual(const vector<FileSnapshot>& first, const vector<FileSnapshot>& second) {
    if (first.size() != second.size()) {
        return false;
    }

    for (int i = 0; i < (int)first.size(); i++) {
        int index = findSnapshotIndex(second, first[i].path);
        if (index == -1 || first[i].lines != second[index].lines) {
            return false;
        }
    }
    return true;
}

bool isNumericName(const string& name) {
    if (name == "") {
        return false;
    }
    for (int i = 0; i < (int)name.size(); i++) {
        if (name[i] < '0' || name[i] > '9') {
            return false;
        }
    }
    return true;
}

int parseCommitId(const string& text) {
    if (!isNumericName(text)) {
        throw runtime_error("invalid commit ID");
    }

    int value = 0;
    for (int i = 0; i < (int)text.size(); i++) {
        int digit = text[i] - '0';
        if (value > (numeric_limits<int>::max() - digit) / 10) {
            throw runtime_error("commit ID is out of range");
        }
        value = value * 10 + digit;
    }
    return value;
}

bool isPathInside(const string& path, const string& rootPath) {
    if (rootPath == "/") {
        return true;
    }
    if (path == rootPath) {
        return true;
    }
    if (path.size() <= rootPath.size()) {
        return false;
    }
    if (path.compare(0, rootPath.size(), rootPath) != 0) {
        return false;
    }
    return path[rootPath.size()] == '/';
}

string relativeToRoot(const string& absolutePath, const string& rootPath) {
    if (!isPathInside(absolutePath, rootPath)) {
        throw runtime_error("current directory is outside the repository");
    }
    if (absolutePath == rootPath) {
        return "";
    }
    if (rootPath == "/") {
        return absolutePath.substr(1);
    }
    return absolutePath.substr(rootPath.size() + 1);
}

bool isSameOrDescendantPath(const string& path, const string& parentPath) {
    if (path == parentPath) {
        return true;
    }
    if (parentPath.empty() || path.size() <= parentPath.size()) {
        return false;
    }
    return path.compare(0, parentPath.size(), parentPath) == 0 &&
           path[parentPath.size()] == '/';
}

bool pathsOverlap(const string& first, const string& second) {
    return isSameOrDescendantPath(first, second) ||
           isSameOrDescendantPath(second, first);
}

vector<string> absolutePartsForSnapshotPath(const string& rootPath, const string& relativePath) {
    vector<string> result = FileSystem::splitPath(rootPath);
    vector<string> fileParts = FileSystem::splitPath(relativePath);
    for (int i = 0; i < (int)fileParts.size(); i++) {
        result.push_back(fileParts[i]);
    }
    return result;
}

// ============================================================
// 4) Git engine
// ============================================================

class GitEngine {
private:
    vector<Repository> repositories;
    string configuredUserName;
    string configuredUserEmail;

    Repository* getCurrentRepository(FileSystem& fileSystem) {
        string current = fileSystem.getCurrentPath();
        for (int i = 0; i < (int)repositories.size(); i++) {
            if (isPathInside(current, repositories[i].rootPath)) {
                return &repositories[i];
            }
        }
        return NULL;
    }

    const Repository* getCurrentRepository(const FileSystem& fileSystem) const {
        string current = fileSystem.getCurrentPath();
        for (int i = 0; i < (int)repositories.size(); i++) {
            if (isPathInside(current, repositories[i].rootPath)) {
                return &repositories[i];
            }
        }
        return NULL;
    }

    vector<FileSnapshot> getHeadSnapshot(const Repository& repository) const {
        int headId = repository.getHeadId();
        if (headId == 0) {
            return vector<FileSnapshot>();
        }

        int commitIndex = repository.findCommitIndex(headId);
        if (commitIndex == -1) {
            throw runtime_error("HEAD points to an unknown commit");
        }
        return repository.commits[commitIndex].snapshot;
    }

    const Commit* getCommit(const Repository& repository, int commitId) const {
        int index = repository.findCommitIndex(commitId);
        if (index == -1) {
            return NULL;
        }
        return &repository.commits[index];
    }

    Commit* getCommit(Repository& repository, int commitId) {
        int index = repository.findCommitIndex(commitId);
        if (index == -1) {
            return NULL;
        }
        return &repository.commits[index];
    }

    StatusInfo calculateStatus(const Repository& repository, const FileSystem& fileSystem) const {
        StatusInfo status;
        vector<FileSnapshot> head = getHeadSnapshot(repository);

        // Compare Staging Area with HEAD.
        for (int i = 0; i < (int)repository.staging.size(); i++) {
            const FileSnapshot& stagedFile = repository.staging[i];
            int headIndex = findSnapshotIndex(head, stagedFile.path);

            if (headIndex == -1) {
                status.stagedNew.push_back(stagedFile.path);
            } else if (head[headIndex].lines != stagedFile.lines) {
                status.stagedModified.push_back(stagedFile.path);
            }
        }

        for (int i = 0; i < (int)head.size(); i++) {
            if (!snapshotContains(repository.staging, head[i].path)) {
                status.stagedDeleted.push_back(head[i].path);
            }
        }

        // Compare Working Directory with Staging Area.
        for (int i = 0; i < (int)repository.staging.size(); i++) {
            vector<string> absoluteParts = absolutePartsForSnapshotPath(repository.rootPath,
                                                                          repository.staging[i].path);
            if (!fileSystem.fileExistsAbsolute(absoluteParts)) {
                status.deletedNotStaged.push_back(repository.staging[i].path);
            } else {
                vector<string> workingLines = fileSystem.readFileAbsolute(absoluteParts);
                if (workingLines != repository.staging[i].lines) {
                    status.modifiedNotStaged.push_back(repository.staging[i].path);
                }
            }
        }

        // Any Working Directory file not present in Staging is untracked.
        vector<string> rootParts = FileSystem::splitPath(repository.rootPath);
        vector<FileSnapshot> workingFiles = fileSystem.collectFilesUnder(rootParts, "");
        for (int i = 0; i < (int)workingFiles.size(); i++) {
            if (!snapshotContains(repository.staging, workingFiles[i].path)) {
                status.untracked.push_back(workingFiles[i].path);
            }
        }

        sort(status.stagedNew.begin(), status.stagedNew.end());
        sort(status.stagedModified.begin(), status.stagedModified.end());
        sort(status.stagedDeleted.begin(), status.stagedDeleted.end());
        sort(status.modifiedNotStaged.begin(), status.modifiedNotStaged.end());
        sort(status.deletedNotStaged.begin(), status.deletedNotStaged.end());
        sort(status.untracked.begin(), status.untracked.end());
        return status;
    }

    void printStatus(const Repository& repository, const FileSystem& fileSystem) const {
        StatusInfo status = calculateStatus(repository, fileSystem);

        if (repository.detached) {
            cout << "HEAD detached at " << repository.detachedCommitId << endl;
        } else {
            cout << "On branch " << repository.currentBranch << endl;
        }

        bool printedSection = false;

        if (status.hasStagedChanges()) {
            cout << endl << "Staged changes:" << endl;
            for (int i = 0; i < (int)status.stagedNew.size(); i++) {
                cout << "    new file: " << status.stagedNew[i] << endl;
            }
            for (int i = 0; i < (int)status.stagedModified.size(); i++) {
                cout << "    modified: " << status.stagedModified[i] << endl;
            }
            for (int i = 0; i < (int)status.stagedDeleted.size(); i++) {
                cout << "    deleted: " << status.stagedDeleted[i] << endl;
            }
            printedSection = true;
        }

        if (status.hasModifiedChanges()) {
            cout << endl << "Modified (not staged):" << endl;
            for (int i = 0; i < (int)status.modifiedNotStaged.size(); i++) {
                cout << "    modified: " << status.modifiedNotStaged[i] << endl;
            }
            for (int i = 0; i < (int)status.deletedNotStaged.size(); i++) {
                cout << "    deleted: " << status.deletedNotStaged[i] << endl;
            }
            printedSection = true;
        }

        if (status.untracked.size() > 0) {
            cout << endl << "Untracked files:" << endl;
            for (int i = 0; i < (int)status.untracked.size(); i++) {
                cout << "    " << status.untracked[i] << endl;
            }
            printedSection = true;
        }

        if (!printedSection) {
            cout << endl << "nothing to commit, working tree clean" << endl;
        }
    }

    void requireCleanForSwitchOrMerge(const Repository& repository,
                                      const FileSystem& fileSystem) const {
        StatusInfo status = calculateStatus(repository, fileSystem);
        if (status.isDirtyForCheckoutOrMerge()) {
            throw runtime_error("you have uncommitted changes; commit or discard them first");
        }
    }

    void requireCleanForMerge(const Repository& repository,
                              const FileSystem& fileSystem) const {
        StatusInfo status = calculateStatus(repository, fileSystem);
        if (status.isDirtyForCheckoutOrMerge()) {
            throw runtime_error("you have staged or modified changes; commit or discard them before merging");
        }
        // Untracked files are allowed when they do not overlap a path that the
        // merge must create or replace. The path-safety check runs before any
        // file-system mutation in mergeBranches.
    }

    void requireNoMergeInProgress(const Repository& repository) const {
        if (repository.mergeInProgress) {
            throw runtime_error("a merge is already in progress; resolve conflicts and commit first");
        }
    }

    void requireCommitIdentity() const {
        if (configuredUserName == "" || configuredUserEmail == "") {
            throw runtime_error("user.name and user.email must be configured before committing");
        }
    }

    void removeResolvedConflict(Repository& repository, const string& path) {
        int index = -1;
        for (int i = 0; i < (int)repository.unresolvedConflicts.size(); i++) {
            if (repository.unresolvedConflicts[i] == path) {
                index = i;
                break;
            }
        }
        if (index != -1) {
            repository.unresolvedConflicts.erase(repository.unresolvedConflicts.begin() + index);
        }
    }

    bool pathIsInsideDirectory(const string& filePath, const string& directoryPrefix) const {
        if (directoryPrefix == "") {
            return true;
        }
        if (filePath == directoryPrefix) {
            return true;
        }
        if (filePath.size() <= directoryPrefix.size()) {
            return false;
        }
        return filePath.compare(0, directoryPrefix.size(), directoryPrefix) == 0 &&
               filePath[directoryPrefix.size()] == '/';
    }

    void addOneFile(Repository& repository, FileSystem& fileSystem, const string& fileName) {
        if (!FileSystem::isValidName(fileName)) {
            throw runtime_error("git add expects a file name in the current directory");
        }

        vector<string> absoluteParts = fileSystem.getCurrentPathParts();
        absoluteParts.push_back(fileName);
        string currentAbsolute = fileSystem.getCurrentPath();
        string relativeDirectory = relativeToRoot(currentAbsolute, repository.rootPath);
        string relativeFilePath = relativeDirectory;
        if (relativeFilePath != "") {
            relativeFilePath += "/";
        }
        relativeFilePath += fileName;

        if (fileSystem.fileExistsAbsolute(absoluteParts)) {
            vector<string> lines = fileSystem.readFileAbsolute(absoluteParts);
            setSnapshotFile(repository.staging, relativeFilePath, lines);
        } else {
            vector<FileSnapshot> head = getHeadSnapshot(repository);
            bool isUnresolvedConflict =
                find(repository.unresolvedConflicts.begin(),
                     repository.unresolvedConflicts.end(),
                     relativeFilePath) != repository.unresolvedConflicts.end();

            if (!snapshotContains(repository.staging, relativeFilePath) &&
                !snapshotContains(head, relativeFilePath) &&
                !isUnresolvedConflict) {
                throw runtime_error("file is neither in the working directory nor tracked: " + fileName);
            }
            // This also supports resolving a delete/modify conflict by choosing
            // deletion when the current branch had already deleted the file.
            removeSnapshotFile(repository.staging, relativeFilePath);
        }

        removeResolvedConflict(repository, relativeFilePath);
    }

    void addCurrentDirectory(Repository& repository, FileSystem& fileSystem) {
        string currentAbsolute = fileSystem.getCurrentPath();
        string currentPrefix = relativeToRoot(currentAbsolute, repository.rootPath);
        vector<string> currentParts = fileSystem.getCurrentPathParts();
        vector<FileSnapshot> files = fileSystem.collectFilesUnder(currentParts, currentPrefix);

        // Stage all existing files in this directory and its subdirectories.
        for (int i = 0; i < (int)files.size(); i++) {
            setSnapshotFile(repository.staging, files[i].path, files[i].lines);
            removeResolvedConflict(repository, files[i].path);
        }

        // Stage deletions for tracked files that disappeared inside this directory.
        vector<string> pathsToRemove;
        for (int i = 0; i < (int)repository.staging.size(); i++) {
            if (pathIsInsideDirectory(repository.staging[i].path, currentPrefix) &&
                !snapshotContains(files, repository.staging[i].path)) {
                pathsToRemove.push_back(repository.staging[i].path);
            }
        }

        vector<FileSnapshot> head = getHeadSnapshot(repository);
        for (int i = 0; i < (int)head.size(); i++) {
            if (pathIsInsideDirectory(head[i].path, currentPrefix) &&
                !snapshotContains(files, head[i].path) &&
                !snapshotContains(repository.staging, head[i].path)) {
                // A previously staged deletion remains deleted.
                pathsToRemove.push_back(head[i].path);
            }
        }

        for (int i = 0; i < (int)pathsToRemove.size(); i++) {
            removeSnapshotFile(repository.staging, pathsToRemove[i]);
            removeResolvedConflict(repository, pathsToRemove[i]);
        }

        // A conflict file can be resolved by staging its current content.
        vector<string> conflictsToResolve;
        for (int i = 0; i < (int)repository.unresolvedConflicts.size(); i++) {
            if (pathIsInsideDirectory(repository.unresolvedConflicts[i], currentPrefix)) {
                conflictsToResolve.push_back(repository.unresolvedConflicts[i]);
            }
        }
        for (int i = 0; i < (int)conflictsToResolve.size(); i++) {
            removeResolvedConflict(repository, conflictsToResolve[i]);
        }
    }

    void resetOneFile(Repository& repository, FileSystem& fileSystem, const string& fileName) {
        if (!FileSystem::isValidName(fileName)) {
            throw runtime_error("git reset expects a file name in the current directory");
        }

        string relativeDirectory = relativeToRoot(fileSystem.getCurrentPath(), repository.rootPath);
        string relativeFilePath = relativeDirectory;
        if (relativeFilePath != "") {
            relativeFilePath += "/";
        }
        relativeFilePath += fileName;

        vector<FileSnapshot> head = getHeadSnapshot(repository);
        int headIndex = findSnapshotIndex(head, relativeFilePath);
        bool existsInStage = snapshotContains(repository.staging, relativeFilePath);

        if (headIndex == -1 && !existsInStage) {
            throw runtime_error("file is not tracked or staged: " + fileName);
        }

        if (headIndex == -1) {
            removeSnapshotFile(repository.staging, relativeFilePath);
        } else {
            setSnapshotFile(repository.staging, relativeFilePath, head[headIndex].lines);
        }
    }

    void createCommit(Repository& repository, const string& message) {
        requireCommitIdentity();

        if (repository.detached) {
            throw runtime_error("cannot commit while HEAD is detached; checkout a branch first");
        }

        if (repository.mergeInProgress && repository.unresolvedConflicts.size() > 0) {
            throw runtime_error("cannot commit: unresolved merge conflicts remain");
        }

        vector<FileSnapshot> head = getHeadSnapshot(repository);
        bool hasChanges = !snapshotsEqual(repository.staging, head);

        // A completed merge is a graph change as well as a possible content
        // change. It must produce a two-parent commit even when the selected
        // resolution leaves the first parent's snapshot unchanged.
        if (!hasChanges && !repository.mergeInProgress) {
            throw runtime_error("NO_COMMIT");
        }

        int branchIndex = repository.findBranchIndex(repository.currentBranch);
        if (branchIndex == -1) {
            throw runtime_error("current branch does not exist");
        }

        int parent1 = repository.getHeadId();
        int parent2 = 0;
        if (repository.mergeInProgress) {
            parent2 = repository.mergeParentId;
            if (parent2 == 0) {
                throw runtime_error("invalid merge state: second parent is missing");
            }
        }

        Commit newCommit;
        newCommit.id = repository.nextCommitId;
        newCommit.parent1 = parent1;
        newCommit.parent2 = parent2;
        newCommit.message = message;
        newCommit.authorName = configuredUserName;
        newCommit.authorEmail = configuredUserEmail;
        newCommit.timestamp = time(NULL);
        newCommit.snapshot = repository.staging;
        sort(newCommit.snapshot.begin(), newCommit.snapshot.end(), FileSystem::snapshotPathLess);

        repository.commits.push_back(newCommit);
        repository.nextCommitId++;
        repository.branches[branchIndex].commitId = newCommit.id;

        cout << "[" << repository.currentBranch << " " << newCommit.id << "] "
             << newCommit.message << endl;

        if (repository.mergeInProgress) {
            repository.mergeInProgress = false;
            repository.mergeTargetBranch = "";
            repository.mergeCurrentBranch = "";
            repository.mergeParentId = 0;
            repository.unresolvedConflicts.clear();
        }
    }

    void printLog(const Repository& repository) const {
        int headId = repository.getHeadId();
        if (headId == 0) {
            throw runtime_error("no commits yet");
        }

        vector<int> reachable;
        vector<int> pending;
        pending.push_back(headId);

        while (pending.size() > 0) {
            int currentId = pending.back();
            pending.pop_back();

            bool alreadySeen = false;
            for (int i = 0; i < (int)reachable.size(); i++) {
                if (reachable[i] == currentId) {
                    alreadySeen = true;
                    break;
                }
            }
            if (alreadySeen || currentId == 0) {
                continue;
            }

            const Commit* commit = getCommit(repository, currentId);
            if (commit == NULL) {
                continue;
            }

            reachable.push_back(currentId);
            if (commit->parent1 != 0) {
                pending.push_back(commit->parent1);
            }
            if (commit->parent2 != 0) {
                pending.push_back(commit->parent2);
            }
        }

        sort(reachable.begin(), reachable.end());
        reverse(reachable.begin(), reachable.end());

        for (int i = 0; i < (int)reachable.size(); i++) {
            const Commit* commit = getCommit(repository, reachable[i]);
            if (commit == NULL) {
                continue;
            }

            tm* localTime = localtime(&commit->timestamp);
            cout << "commit " << commit->id << endl;
            cout << "Author: " << commit->authorName << " <" << commit->authorEmail << ">" << endl;
            cout << "Date:   ";
            if (localTime != NULL) {
                cout << put_time(localTime, "%Y-%m-%d %H:%M:%S");
            } else {
                cout << "unknown";
            }
            cout << endl << endl;
            cout << "    " << commit->message << endl;

            if (i + 1 < (int)reachable.size()) {
                cout << endl;
            }
        }
    }

    vector<int> getAncestors(const Repository& repository, int startId) const {
        vector<int> result;
        vector<int> pending;
        if (startId != 0) {
            pending.push_back(startId);
        }

        while (pending.size() > 0) {
            int currentId = pending.back();
            pending.pop_back();

            bool seen = false;
            for (int i = 0; i < (int)result.size(); i++) {
                if (result[i] == currentId) {
                    seen = true;
                    break;
                }
            }
            if (seen || currentId == 0) {
                continue;
            }

            const Commit* commit = getCommit(repository, currentId);
            if (commit == NULL) {
                continue;
            }

            result.push_back(currentId);
            if (commit->parent1 != 0) {
                pending.push_back(commit->parent1);
            }
            if (commit->parent2 != 0) {
                pending.push_back(commit->parent2);
            }
        }
        return result;
    }

    bool isAncestor(const Repository& repository, int ancestorId, int descendantId) const {
        if (ancestorId == 0) {
            return true;
        }
        if (descendantId == 0) {
            return false;
        }
        vector<int> ancestors = getAncestors(repository, descendantId);
        for (int i = 0; i < (int)ancestors.size(); i++) {
            if (ancestors[i] == ancestorId) {
                return true;
            }
        }
        return false;
    }

    int findCommonAncestor(const Repository& repository, int firstId, int secondId) const {
        vector<int> firstAncestors = getAncestors(repository, firstId);
        vector<int> secondAncestors = getAncestors(repository, secondId);

        int best = 0;
        for (int i = 0; i < (int)firstAncestors.size(); i++) {
            for (int j = 0; j < (int)secondAncestors.size(); j++) {
                if (firstAncestors[i] == secondAncestors[j] && firstAncestors[i] > best) {
                    best = firstAncestors[i];
                }
            }
        }
        return best;
    }

    vector<FileSnapshot> getSnapshotById(const Repository& repository, int id) const {
        if (id == 0) {
            return vector<FileSnapshot>();
        }
        const Commit* commit = getCommit(repository, id);
        if (commit == NULL) {
            throw runtime_error("commit does not exist");
        }
        return commit->snapshot;
    }

    void validateSnapshotPaths(const vector<FileSnapshot>& snapshot) const {
        for (int i = 0; i < (int)snapshot.size(); i++) {
            if (snapshot[i].path.empty()) {
                throw runtime_error("invalid snapshot: empty file path");
            }
            for (int j = i + 1; j < (int)snapshot.size(); j++) {
                if (snapshot[i].path == snapshot[j].path) {
                    throw runtime_error("invalid snapshot: duplicate file path " + snapshot[i].path);
                }
                if (pathsOverlap(snapshot[i].path, snapshot[j].path)) {
                    throw runtime_error("invalid snapshot: file and directory paths overlap");
                }
            }
        }
    }

    void ensureNoUntrackedOverwrite(const Repository& repository,
                                    const FileSystem& fileSystem,
                                    const vector<FileSnapshot>& destinationSnapshot) const {
        vector<FileSnapshot> currentTracked = getHeadSnapshot(repository);
        vector<string> rootParts = FileSystem::splitPath(repository.rootPath);
        vector<FileSnapshot> workingFiles = fileSystem.collectFilesUnder(rootParts, "");

        for (int j = 0; j < (int)destinationSnapshot.size(); j++) {
            vector<string> destinationParts =
                absolutePartsForSnapshotPath(repository.rootPath, destinationSnapshot[j].path);
            if (fileSystem.pathContainsCurrentDirectory(destinationParts)) {
                throw runtime_error("destination would replace the current working directory: " +
                                    destinationSnapshot[j].path);
            }
        }

        for (int i = 0; i < (int)workingFiles.size(); i++) {
            if (snapshotContains(currentTracked, workingFiles[i].path)) {
                continue;
            }

            for (int j = 0; j < (int)destinationSnapshot.size(); j++) {
                if (pathsOverlap(workingFiles[i].path, destinationSnapshot[j].path)) {
                    throw runtime_error("untracked file would be overwritten by destination path: " +
                                        workingFiles[i].path);
                }
            }
        }
    }

    void updateWorkingTreeFromSnapshot(Repository& repository,
                                       FileSystem& fileSystem,
                                       const vector<FileSnapshot>& destinationSnapshot) {
        // Validate all possible path conflicts before changing the Working Directory.
        validateSnapshotPaths(destinationSnapshot);
        ensureNoUntrackedOverwrite(repository, fileSystem, destinationSnapshot);

        vector<FileSnapshot> currentTracked = getHeadSnapshot(repository);

        // Remove tracked files that do not exist in the destination snapshot.
        // setFileAbsolute can then replace the empty directories left behind
        // when a tracked directory tree becomes a file path (or vice versa).
        for (int i = 0; i < (int)currentTracked.size(); i++) {
            if (!snapshotContains(destinationSnapshot, currentTracked[i].path)) {
                vector<string> absoluteParts = absolutePartsForSnapshotPath(repository.rootPath,
                                                                              currentTracked[i].path);
                fileSystem.removeFileAbsolute(absoluteParts);
            }
        }

        // Restore all destination files after the preflight has succeeded.
        for (int i = 0; i < (int)destinationSnapshot.size(); i++) {
            vector<string> absoluteParts = absolutePartsForSnapshotPath(repository.rootPath,
                                                                          destinationSnapshot[i].path);
            fileSystem.setFileAbsolute(absoluteParts, destinationSnapshot[i].lines);
        }

        repository.staging = destinationSnapshot;
        sort(repository.staging.begin(), repository.staging.end(), FileSystem::snapshotPathLess);
    }

    bool sameLineState(bool firstExists,
                       const string& firstLine,
                       bool secondExists,
                       const string& secondLine) const {
        if (firstExists != secondExists) {
            return false;
        }
        if (!firstExists) {
            return true;
        }
        return firstLine == secondLine;
    }

    class MergeFileResult {
    public:
        bool conflict;
        vector<string> lines;

        MergeFileResult() {
            conflict = false;
        }
    };

    MergeFileResult mergeFileLines(const vector<string>& baseLines,
                                   const vector<string>& currentLines,
                                   const vector<string>& targetLines,
                                   const string& targetBranchName) const {
        MergeFileResult result;

        int maximum = (int)baseLines.size();
        if ((int)currentLines.size() > maximum) {
            maximum = (int)currentLines.size();
        }
        if ((int)targetLines.size() > maximum) {
            maximum = (int)targetLines.size();
        }

        for (int i = 0; i < maximum; i++) {
            bool baseExists = i < (int)baseLines.size();
            bool currentExists = i < (int)currentLines.size();
            bool targetExists = i < (int)targetLines.size();

            string baseLine = baseExists ? baseLines[i] : "";
            string currentLine = currentExists ? currentLines[i] : "";
            string targetLine = targetExists ? targetLines[i] : "";

            if (sameLineState(currentExists, currentLine, targetExists, targetLine)) {
                if (currentExists) {
                    result.lines.push_back(currentLine);
                }
            } else if (sameLineState(currentExists, currentLine, baseExists, baseLine)) {
                if (targetExists) {
                    result.lines.push_back(targetLine);
                }
            } else if (sameLineState(targetExists, targetLine, baseExists, baseLine)) {
                if (currentExists) {
                    result.lines.push_back(currentLine);
                }
            } else {
                result.conflict = true;
                result.lines.push_back("<<<<<<< HEAD");
                if (currentExists) {
                    result.lines.push_back(currentLine);
                }
                result.lines.push_back("=======");
                if (targetExists) {
                    result.lines.push_back(targetLine);
                }
                result.lines.push_back(">>>>>>> " + targetBranchName);
            }
        }
        return result;
    }

    void mergeBranches(Repository& repository,
                       FileSystem& fileSystem,
                       const string& targetBranchName) {
        requireNoMergeInProgress(repository);
        if (repository.detached) {
            throw runtime_error("cannot merge while HEAD is detached");
        }

        int targetIndex = repository.findBranchIndex(targetBranchName);
        if (targetIndex == -1) {
            throw runtime_error("branch does not exist: " + targetBranchName);
        }

        requireCleanForMerge(repository, fileSystem);

        int currentId = repository.getHeadId();
        int targetId = repository.branches[targetIndex].commitId;

        if (isAncestor(repository, targetId, currentId)) {
            cout << "Already up to date" << endl;
            return;
        }

        if (isAncestor(repository, currentId, targetId)) {
            vector<FileSnapshot> targetSnapshot = getSnapshotById(repository, targetId);
            updateWorkingTreeFromSnapshot(repository, fileSystem, targetSnapshot);
            int currentIndex = repository.findBranchIndex(repository.currentBranch);
            repository.branches[currentIndex].commitId = targetId;
            cout << "Fast-forward" << endl;
            return;
        }

        // A non-fast-forward merge creates a merge commit, so identity is needed now.
        requireCommitIdentity();

        int baseId = findCommonAncestor(repository, currentId, targetId);
        vector<FileSnapshot> baseSnapshot = getSnapshotById(repository, baseId);
        vector<FileSnapshot> currentSnapshot = getSnapshotById(repository, currentId);
        vector<FileSnapshot> targetSnapshot = getSnapshotById(repository, targetId);

        vector<string> allPaths;
        for (int i = 0; i < (int)baseSnapshot.size(); i++) {
            allPaths.push_back(baseSnapshot[i].path);
        }
        for (int i = 0; i < (int)currentSnapshot.size(); i++) {
            if (find(allPaths.begin(), allPaths.end(), currentSnapshot[i].path) == allPaths.end()) {
                allPaths.push_back(currentSnapshot[i].path);
            }
        }
        for (int i = 0; i < (int)targetSnapshot.size(); i++) {
            if (find(allPaths.begin(), allPaths.end(), targetSnapshot[i].path) == allPaths.end()) {
                allPaths.push_back(targetSnapshot[i].path);
            }
        }
        sort(allPaths.begin(), allPaths.end());

        vector<FileSnapshot> mergedSnapshot = currentSnapshot;
        vector<FileSnapshot> conflictWorkingFiles;
        vector<string> conflictPaths;
        vector<string> conflictMessages;

        // Build a result for every file path.
        for (int i = 0; i < (int)allPaths.size(); i++) {
            string path = allPaths[i];
            int baseIndex = findSnapshotIndex(baseSnapshot, path);
            int currentIndex = findSnapshotIndex(currentSnapshot, path);
            int targetFileIndex = findSnapshotIndex(targetSnapshot, path);

            bool baseExists = baseIndex != -1;
            bool currentExists = currentIndex != -1;
            bool targetExists = targetFileIndex != -1;

            vector<string> baseLines;
            vector<string> currentLines;
            vector<string> targetLines;
            if (baseExists) {
                baseLines = baseSnapshot[baseIndex].lines;
            }
            if (currentExists) {
                currentLines = currentSnapshot[currentIndex].lines;
            }
            if (targetExists) {
                targetLines = targetSnapshot[targetFileIndex].lines;
            }

            // Both branches deleted the file.
            if (!currentExists && !targetExists) {
                removeSnapshotFile(mergedSnapshot, path);
                continue;
            }

            // File exists in only one branch.
            if (!currentExists && targetExists) {
                if (!baseExists || targetLines == baseLines) {
                    // Added only in target, or deletion on current against unchanged target.
                    if (!baseExists) {
                        setSnapshotFile(mergedSnapshot, path, targetLines);
                    } else {
                        removeSnapshotFile(mergedSnapshot, path);
                    }
                } else {
                    // Target modified a file that current deleted.
                    conflictPaths.push_back(path);
                    conflictWorkingFiles.push_back(FileSnapshot(path, targetLines));
                    conflictMessages.push_back("delete/modify");
                }
                continue;
            }

            if (currentExists && !targetExists) {
                if (!baseExists || currentLines == baseLines) {
                    // Added only in current, or deletion on target against unchanged current.
                    if (!baseExists) {
                        setSnapshotFile(mergedSnapshot, path, currentLines);
                    } else {
                        removeSnapshotFile(mergedSnapshot, path);
                    }
                } else {
                    // Current modified a file that target deleted.
                    conflictPaths.push_back(path);
                    conflictWorkingFiles.push_back(FileSnapshot(path, currentLines));
                    conflictMessages.push_back("delete/modify");
                }
                continue;
            }

            // Both sides contain the file.
            if (currentLines == targetLines) {
                setSnapshotFile(mergedSnapshot, path, currentLines);
            } else if (baseExists && currentLines == baseLines) {
                setSnapshotFile(mergedSnapshot, path, targetLines);
            } else if (baseExists && targetLines == baseLines) {
                setSnapshotFile(mergedSnapshot, path, currentLines);
            } else if (!baseExists) {
                // Added independently on both branches with different content.
                // The common version is treated as an empty file, so every
                // line number whose content differs (including a line that
                // exists on only one side) becomes its own conflict block.
                vector<string> mergedLines;
                size_t lineCount = max(currentLines.size(), targetLines.size());
                for (size_t line = 0; line < lineCount; line++) {
                    bool hasCurrent = line < currentLines.size();
                    bool hasTarget = line < targetLines.size();
                    if (hasCurrent && hasTarget && currentLines[line] == targetLines[line]) {
                        mergedLines.push_back(currentLines[line]);
                        continue;
                    }
                    mergedLines.push_back("<<<<<<< HEAD");
                    if (hasCurrent) {
                        mergedLines.push_back(currentLines[line]);
                    }
                    mergedLines.push_back("=======");
                    if (hasTarget) {
                        mergedLines.push_back(targetLines[line]);
                    }
                    mergedLines.push_back(">>>>>>> " + targetBranchName);
                }
                conflictPaths.push_back(path);
                conflictWorkingFiles.push_back(FileSnapshot(path, mergedLines));
                conflictMessages.push_back("content");
            } else {
                MergeFileResult fileResult = mergeFileLines(baseLines,
                                                            currentLines,
                                                            targetLines,
                                                            targetBranchName);
                if (fileResult.conflict) {
                    conflictPaths.push_back(path);
                    conflictWorkingFiles.push_back(FileSnapshot(path, fileResult.lines));
                    conflictMessages.push_back("content");
                } else {
                    setSnapshotFile(mergedSnapshot, path, fileResult.lines);
                }
            }
        }

        // Check the complete set of paths that will be written, including
        // conflict-marker files, before changing either the Working Directory
        // or Staging. Untracked files that do not overlap these paths are kept.
        vector<FileSnapshot> plannedFiles = mergedSnapshot;
        for (int i = 0; i < (int)conflictWorkingFiles.size(); i++) {
            if (!snapshotContains(plannedFiles, conflictWorkingFiles[i].path)) {
                plannedFiles.push_back(conflictWorkingFiles[i]);
            }
        }
        validateSnapshotPaths(plannedFiles);
        ensureNoUntrackedOverwrite(repository, fileSystem, plannedFiles);

        // Apply all non-conflicting results to both Working Directory and Staging.
        for (int i = 0; i < (int)currentSnapshot.size(); i++) {
            if (!snapshotContains(mergedSnapshot, currentSnapshot[i].path)) {
                bool isConflict = find(conflictPaths.begin(), conflictPaths.end(), currentSnapshot[i].path)
                                  != conflictPaths.end();
                if (!isConflict) {
                    vector<string> absoluteParts = absolutePartsForSnapshotPath(repository.rootPath,
                                                                                  currentSnapshot[i].path);
                    fileSystem.removeFileAbsolute(absoluteParts);
                }
            }
        }

        for (int i = 0; i < (int)mergedSnapshot.size(); i++) {
            bool isConflict = find(conflictPaths.begin(), conflictPaths.end(), mergedSnapshot[i].path)
                              != conflictPaths.end();
            if (!isConflict) {
                vector<string> absoluteParts = absolutePartsForSnapshotPath(repository.rootPath,
                                                                              mergedSnapshot[i].path);
                fileSystem.setFileAbsolute(absoluteParts, mergedSnapshot[i].lines);
            }
        }
        repository.staging = mergedSnapshot;
        sort(repository.staging.begin(), repository.staging.end(), FileSystem::snapshotPathLess);

        // Conflict files are written only to the Working Directory, not Staging.
        repository.unresolvedConflicts.clear();
        for (int i = 0; i < (int)conflictWorkingFiles.size(); i++) {
            vector<string> absoluteParts = absolutePartsForSnapshotPath(repository.rootPath,
                                                                          conflictWorkingFiles[i].path);
            fileSystem.setFileAbsolute(absoluteParts, conflictWorkingFiles[i].lines);
            repository.unresolvedConflicts.push_back(conflictWorkingFiles[i].path);
        }

        if (conflictPaths.size() > 0) {
            repository.mergeInProgress = true;
            repository.mergeTargetBranch = targetBranchName;
            repository.mergeCurrentBranch = repository.currentBranch;
            repository.mergeParentId = targetId;

            for (int i = 0; i < (int)conflictPaths.size(); i++) {
                if (conflictMessages[i] == "content") {
                    cout << "CONFLICT (content): Merge conflict in " << conflictPaths[i] << endl;
                } else {
                    cout << "CONFLICT (delete/modify): " << conflictPaths[i] << endl;
                }
            }
            cout << "Automatic merge failed; fix conflicts and then commit the result." << endl;
            return;
        }

        // No conflicts: create the two-parent merge commit automatically.
        repository.mergeInProgress = true;
        repository.mergeTargetBranch = targetBranchName;
        repository.mergeCurrentBranch = repository.currentBranch;
        repository.mergeParentId = targetId;
        string mergeMessage = "Merge branch '" + targetBranchName + "' into " + repository.currentBranch;
        createCommit(repository, mergeMessage);
    }

    void checkoutBranch(Repository& repository,
                        FileSystem& fileSystem,
                        const string& branchName) {
        requireNoMergeInProgress(repository);
        int branchIndex = repository.findBranchIndex(branchName);
        if (branchIndex == -1) {
            throw runtime_error("branch does not exist: " + branchName);
        }

        if (!repository.detached && repository.currentBranch == branchName) {
            cout << "Already on '" << branchName << "'" << endl;
            return;
        }

        requireCleanForSwitchOrMerge(repository, fileSystem);
        vector<FileSnapshot> destination = getSnapshotById(repository,
                                                             repository.branches[branchIndex].commitId);
        updateWorkingTreeFromSnapshot(repository, fileSystem, destination);

        repository.detached = false;
        repository.detachedCommitId = 0;
        repository.currentBranch = branchName;
        cout << "Switched to branch '" << branchName << "'" << endl;
    }

    void checkoutCommit(Repository& repository,
                        FileSystem& fileSystem,
                        int commitId) {
        requireNoMergeInProgress(repository);
        if (repository.findCommitIndex(commitId) == -1) {
            throw runtime_error("commit does not exist: " + to_string(commitId));
        }

        if (repository.detached && repository.detachedCommitId == commitId) {
            cout << "HEAD is already at " << commitId << endl;
            return;
        }

        requireCleanForSwitchOrMerge(repository, fileSystem);
        vector<FileSnapshot> destination = getSnapshotById(repository, commitId);
        updateWorkingTreeFromSnapshot(repository, fileSystem, destination);

        repository.detached = true;
        repository.detachedCommitId = commitId;
        cout << "HEAD is now at " << commitId << endl;
    }

public:
    GitEngine() {
        configuredUserName = "";
        configuredUserEmail = "";
    }

    void execute(const vector<string>& tokens, FileSystem& fileSystem) {
        if (tokens.size() < 2 || tokens[0] != "git") {
            throw runtime_error("invalid git command");
        }

        string command = tokens[1];

        if (command == "config") {
            if (tokens.size() != 4) {
                throw runtime_error("usage: git config user.name|user.email \"VALUE\"");
            }
            if (tokens[2] == "user.name") {
                configuredUserName = tokens[3];
                cout << "User name set" << endl;
            } else if (tokens[2] == "user.email") {
                configuredUserEmail = tokens[3];
                cout << "User email set" << endl;
            } else {
                throw runtime_error("unsupported config key: " + tokens[2]);
            }
            return;
        }

        if (command == "init") {
            if (tokens.size() != 2) {
                throw runtime_error("usage: git init");
            }

            string currentPath = fileSystem.getCurrentPath();
            for (int i = 0; i < (int)repositories.size(); i++) {
                if (isPathInside(currentPath, repositories[i].rootPath) ||
                    isPathInside(repositories[i].rootPath, currentPath)) {
                    throw runtime_error("cannot initialize a nested or overlapping repository");
                }
            }

            Repository repository;
            repository.rootPath = currentPath;
            repository.currentBranch = "main";
            repository.detached = false;
            repository.branches.push_back(Branch("main", 0));
            repositories.push_back(repository);
            cout << "Initialized empty Git repository in " << currentPath << endl;
            return;
        }

        Repository* repository = getCurrentRepository(fileSystem);
        if (repository == NULL) {
            throw runtime_error("not a git repository (or any of the parent directories)");
        }

        if (command == "add") {
            if (tokens.size() != 3) {
                throw runtime_error("usage: git add <FILE_NAME|.>");
            }
            if (tokens[2] == ".") {
                addCurrentDirectory(*repository, fileSystem);
            } else {
                addOneFile(*repository, fileSystem, tokens[2]);
            }
            return;
        }

        if (command == "reset") {
            if (tokens.size() != 3) {
                throw runtime_error("usage: git reset <FILE_NAME>");
            }
            resetOneFile(*repository, fileSystem, tokens[2]);
            return;
        }

        if (command == "commit") {
            if (tokens.size() != 4 || tokens[2] != "-m") {
                throw runtime_error("usage: git commit -m \"MESSAGE\"");
            }

            try {
                createCommit(*repository, tokens[3]);
            } catch (const runtime_error& error) {
                if (string(error.what()) == "NO_COMMIT") {
                    StatusInfo status = calculateStatus(*repository, fileSystem);
                    if (!status.hasModifiedChanges() && status.untracked.size() == 0) {
                        cout << "nothing to commit, working tree clean" << endl;
                    } else {
                        cout << "no changes added to commit" << endl;
                    }
                } else {
                    throw;
                }
            }
            return;
        }

        if (command == "status") {
            if (tokens.size() != 2) {
                throw runtime_error("usage: git status");
            }
            printStatus(*repository, fileSystem);
            return;
        }

        if (command == "log") {
            if (tokens.size() != 2) {
                throw runtime_error("usage: git log");
            }
            printLog(*repository);
            return;
        }

        if (command == "branch") {
            if (tokens.size() == 2) {
                vector<string> names;
                for (int i = 0; i < (int)repository->branches.size(); i++) {
                    names.push_back(repository->branches[i].name);
                }
                sort(names.begin(), names.end());
                for (int i = 0; i < (int)names.size(); i++) {
                    if (!repository->detached && names[i] == repository->currentBranch) {
                        cout << "* ";
                    } else {
                        cout << "  ";
                    }
                    cout << names[i] << endl;
                }
                return;
            }

            if (tokens.size() == 3) {
                string branchName = tokens[2];
                if (!FileSystem::isValidName(branchName) || isNumericName(branchName)) {
                    throw runtime_error("invalid branch name");
                }
                if (repository->getHeadId() == 0) {
                    throw runtime_error("cannot create a branch before the first commit");
                }
                if (repository->findBranchIndex(branchName) != -1) {
                    throw runtime_error("branch already exists: " + branchName);
                }
                repository->branches.push_back(Branch(branchName, repository->getHeadId()));
                return;
            }

            if (tokens.size() == 4 && tokens[2] == "-d") {
                string branchName = tokens[3];
                int index = repository->findBranchIndex(branchName);
                if (index == -1) {
                    throw runtime_error("branch does not exist: " + branchName);
                }
                if (!repository->detached && repository->currentBranch == branchName) {
                    throw runtime_error("cannot delete the current branch");
                }
                repository->branches.erase(repository->branches.begin() + index);
                cout << "Deleted branch " << branchName << endl;
                return;
            }

            throw runtime_error("usage: git branch [NAME] | git branch -d NAME");
        }

        if (command == "checkout") {
            if (tokens.size() != 3) {
                throw runtime_error("usage: git checkout <BRANCH_NAME|COMMIT_ID>");
            }
            requireNoMergeInProgress(*repository);
            if (isNumericName(tokens[2])) {
                int commitId = parseCommitId(tokens[2]);
                checkoutCommit(*repository, fileSystem, commitId);
            } else {
                checkoutBranch(*repository, fileSystem, tokens[2]);
            }
            return;
        }

        if (command == "diff") {
            if (tokens.size() != 3) {
                throw runtime_error("usage: git diff <FILE_NAME>");
            }
            if (!FileSystem::isValidName(tokens[2])) {
                throw runtime_error("git diff expects a file name in the current directory");
            }

            string relativeDirectory = relativeToRoot(fileSystem.getCurrentPath(), repository->rootPath);
            string relativeFilePath = relativeDirectory;
            if (relativeFilePath != "") {
                relativeFilePath += "/";
            }
            relativeFilePath += tokens[2];

            int stageIndex = findSnapshotIndex(repository->staging, relativeFilePath);
            if (stageIndex == -1) {
                throw runtime_error("file is untracked or not present in Staging: " + tokens[2]);
            }

            vector<string> absoluteParts = fileSystem.getCurrentPathParts();
            absoluteParts.push_back(tokens[2]);
            if (!fileSystem.fileExistsAbsolute(absoluteParts)) {
                throw runtime_error("file does not exist: " + tokens[2]);
            }

            vector<string> oldLines = repository->staging[stageIndex].lines;
            vector<string> newLines = fileSystem.readFileAbsolute(absoluteParts);
            int maximum = (int)oldLines.size();
            if ((int)newLines.size() > maximum) {
                maximum = (int)newLines.size();
            }

            for (int i = 0; i < maximum; i++) {
                bool oldExists = i < (int)oldLines.size();
                bool newExists = i < (int)newLines.size();
                if (oldExists && newExists && oldLines[i] == newLines[i]) {
                    continue;
                }
                cout << "Line " << (i + 1) << ":" << endl;
                if (oldExists) {
                    cout << "- " << oldLines[i] << endl;
                }
                if (newExists) {
                    cout << "+ " << newLines[i] << endl;
                }
            }
            return;
        }

        if (command == "merge") {
            if (tokens.size() != 3) {
                throw runtime_error("usage: git merge <BRANCH_NAME>");
            }
            mergeBranches(*repository, fileSystem, tokens[2]);
            return;
        }

        throw runtime_error("unknown git command: " + command);
    }
};

// ============================================================
// 5) Command parser and shell commands
// ============================================================

vector<string> tokenize(const string& line) {
    vector<string> tokens;
    string current = "";
    bool inQuotes = false;
    bool tokenStarted = false;

    for (int i = 0; i < (int)line.size(); i++) {
        char ch = line[i];

        if (ch == '\\' && inQuotes && i + 1 < (int)line.size() &&
            (line[i + 1] == '"' || line[i + 1] == '\\')) {
            current += line[i + 1];
            i++;
            tokenStarted = true;
            continue;
        }

        if (ch == '"') {
            inQuotes = !inQuotes;
            tokenStarted = true;
            continue;
        }

        if (!inQuotes && isspace((unsigned char)ch)) {
            if (tokenStarted) {
                tokens.push_back(current);
                current = "";
                tokenStarted = false;
            }
            continue;
        }

        if (!inQuotes && ch == '>') {
            if (tokenStarted) {
                tokens.push_back(current);
                current = "";
                tokenStarted = false;
            }
            if (i + 1 < (int)line.size() && line[i + 1] == '>') {
                tokens.push_back(">>");
                i++;
            } else {
                tokens.push_back(">");
            }
            continue;
        }

        current += ch;
        tokenStarted = true;
    }

    if (inQuotes) {
        throw runtime_error("missing closing double quote");
    }

    if (tokenStarted) {
        tokens.push_back(current);
    }
    return tokens;
}

class CommandProcessor {
private:
    FileSystem fileSystem;
    GitEngine gitEngine;

    void executeEcho(const vector<string>& tokens) {
        if (tokens.size() != 4 || (tokens[2] != ">" && tokens[2] != ">>")) {
            throw runtime_error("usage: echo \"TEXT\" > FILE_NAME or echo \"TEXT\" >> FILE_NAME");
        }

        if (tokens[2] == ">") {
            fileSystem.writeFile(tokens[3], tokens[1]);
        } else {
            fileSystem.appendFile(tokens[3], tokens[1]);
        }
    }

public:
    void executeLine(const string& line) {
        vector<string> tokens = tokenize(line);
        if (tokens.size() == 0) {
            return;
        }

        if (tokens[0] == "exit") {
            if (tokens.size() != 1) {
                throw runtime_error("usage: exit");
            }
            throw runtime_error("__EXIT__");
        }

        if (tokens[0] == "pwd") {
            if (tokens.size() != 1) {
                throw runtime_error("usage: pwd");
            }
            cout << fileSystem.getCurrentPath() << endl;
            return;
        }

        if (tokens[0] == "mkdir") {
            if (tokens.size() != 2) {
                throw runtime_error("usage: mkdir <DIRECTORY_NAME>");
            }
            fileSystem.makeDirectory(tokens[1]);
            return;
        }

        if (tokens[0] == "cd") {
            if (tokens.size() != 2) {
                throw runtime_error("usage: cd <DIRECTORY_ADDRESS>");
            }
            fileSystem.changeDirectory(tokens[1]);
            return;
        }

        if (tokens[0] == "ls") {
            if (tokens.size() != 1) {
                throw runtime_error("usage: ls");
            }
            vector<string> names = fileSystem.listCurrentDirectory();
            for (int i = 0; i < (int)names.size(); i++) {
                cout << names[i] << endl;
            }
            return;
        }

        if (tokens[0] == "touch") {
            if (tokens.size() != 2) {
                throw runtime_error("usage: touch <FILE_NAME>");
            }
            fileSystem.touchFile(tokens[1]);
            return;
        }

        if (tokens[0] == "echo") {
            executeEcho(tokens);
            return;
        }

        if (tokens[0] == "cat") {
            if (tokens.size() != 2) {
                throw runtime_error("usage: cat <FILE_NAME>");
            }
            vector<string> lines = fileSystem.readFile(tokens[1]);
            for (int i = 0; i < (int)lines.size(); i++) {
                cout << lines[i] << endl;
            }
            return;
        }

        if (tokens[0] == "rm") {
            if (tokens.size() != 2) {
                throw runtime_error("usage: rm <FILE_NAME>");
            }
            fileSystem.removeFile(tokens[1]);
            return;
        }

        if (tokens[0] == "git") {
            gitEngine.execute(tokens, fileSystem);
            return;
        }

        throw runtime_error("unknown command: " + tokens[0]);
    }
};

int main() {
    CommandProcessor commandProcessor;
    string line;

    while (true) {
        cout << "$ ";
        if (!getline(cin, line)) {
            break;
        }

        try {
            commandProcessor.executeLine(line);
        } catch (const runtime_error& error) {
            if (string(error.what()) == "__EXIT__") {
                break;
            }
            cout << "Error: " << error.what() << endl;
        } catch (...) {
            cout << "Error: an unexpected error occurred" << endl;
        }
    }

    return 0;
}

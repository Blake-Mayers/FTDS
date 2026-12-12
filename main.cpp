#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <fcntl.h>
#include <time.h>

#include <cstdio>
#include <queue>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <ctime>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <list>
#include <openssl/evp.h>
#include <queue>

namespace fs = std::filesystem;
using namespace std;

struct FileRecords{
    long long sizeInBytes;
    string fileName;
    string modDate;
    string createDate;
    string hash;
};

struct TrackedFile {
    string filePath;
    list<FileRecords> snapshots;
};

vector<string> getPaths(string startingDirectory);
void scan(vector<TrackedFile>& trackedFiles);
void printAllFiles(const vector<TrackedFile>& trackedFiles);
static string formatTimestamp(time_t timestamp);
FileRecords buildFileRecord(const struct stat& stats, const char* path);

int main(){
    vector<TrackedFile> trackedFiles;
    char input[100];

    printf("Please enter a function you would like to perform. You options are listed below:\n1. scan\n2. print\n3. exit\n\n: ");
    scanf("%s", input);

    while(strcmp(input, "exit") != 0){
        if(strcmp(input, "scan") == 0){
            scan(trackedFiles);
            printf("\nScan successful!\n");
        }
        else if (strcmp(input, "print") == 0){
            printAllFiles(trackedFiles);        }
        else{
            printf("\nThat is not a valid funtion.\n");
        }
        printf("Please enter a function you would like to perform. You options are listed below:\n1. scan\n2. print\n3. exit\n\n: ");
        scanf("%s", input);

    }


    return 0;

}

string formatTimestamp(time_t timestamp) {
    char buffer[64];
    struct tm dt;

    if (localtime_r(&timestamp, &dt) != nullptr && strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &dt) != 0) {
        return string(buffer);
    }
    else
        return "unavailable";
}

string hashFile(const char* path){
    FILE *file;
    char buffer[8192];
    unsigned char output[EVP_MAX_MD_SIZE];
    size_t len;
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();

    file = fopen(path, "rb");

    if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1) {
        EVP_MD_CTX_free(ctx);
        fclose(file);
        return "unavailable";
    }

    if(file == NULL)
        return "unavailable";
    else{
        while ((len = fread(buffer, 1, sizeof(buffer), file)) != 0) {
                EVP_DigestUpdate(ctx, buffer, len);
            }
            fclose(file);
        
            unsigned char output[EVP_MAX_MD_SIZE];
            unsigned int outputLen = 0;
            EVP_DigestFinal_ex(ctx, output, &outputLen);
            EVP_MD_CTX_free(ctx);

            char hexHash[EVP_MAX_MD_SIZE * 2 + 1];
            for (unsigned int i = 0; i < outputLen; i++) {
                snprintf(hexHash + (i * 2), 3, "%02x", output[i]);
            }

            return string(hexHash, outputLen * 2);
    }
}

FileRecords buildFileRecord(const struct stat& stats, const char* path) {
    FileRecords record;
    record.sizeInBytes = stats.st_size;
    record.fileName = path;
    record.modDate = formatTimestamp(stats.st_mtime);
    record.hash = hashFile(path);

    struct statx birth = {};
    if (statx(AT_FDCWD, path, 0, STATX_BTIME, &birth) == 0 && (birth.stx_mask & STATX_BTIME)) {
        record.createDate = formatTimestamp(static_cast<time_t>(birth.stx_btime.tv_sec));
    } else {
        record.createDate = "unavailable";
    }

    return record;
}

vector<string> getPaths(string startingDirectory){
    vector<string> result = {};
    vector<string> more = {};
    queue<string> subdirectories = {};
    for (const auto & entry : fs::directory_iterator(startingDirectory)){
        if (entry.path().filename().c_str()[0] == '.')
            continue;
        if (!(is_directory(entry.path())))
            result.push_back(entry.path().string());
        else{
            subdirectories.push(entry.path().string());
        }
    }
    while (!(subdirectories.empty())){
        more = getPaths(subdirectories.front());
        result.insert(result.end(), more.begin(), more.end());
        subdirectories.pop();
    }
    return result;
}

void changeCheck(vector<TrackedFile>& trackedFiles, string path){
    
}

void scan(vector<TrackedFile>& trackedFiles) {
    struct stat stats;
    vector<string> paths = getPaths("..");

    for (size_t i = 0; i < paths.size(); i++) {
        if (stat(paths[i].c_str(), &stats) == 0) {
            FileRecords snapshot = buildFileRecord(stats, paths[i].c_str());

            // Check if this file path is already in trackedFiles
            bool found = false;
            for (size_t j = 0; j < trackedFiles.size(); j++) {
                if (trackedFiles[j].filePath == paths[i]) {
                    trackedFiles[j].snapshots.push_back(snapshot);
                    found = true;
                    break;
                }
            }

            // If this is the first time seeing this file, create a new TrackedFile entry
            if (!found) {
                TrackedFile newFile;
                newFile.filePath = paths[i];
                newFile.snapshots.push_back(snapshot);
                trackedFiles.push_back(newFile);
            }
            else if (found) {
                changeCheck(trackedFiles, paths[i]);
            }
        } else {
            printf("Unable to get file properties.\nPlease check whether '%s' file exists.\n", paths[i].c_str());
        }
    }
}

void printAllFiles(const vector<TrackedFile>& trackedFiles) {
    if (trackedFiles.empty()) {
        printf("\nNo scans recorded yet.\n");
        return;
    }

    for (size_t i = 0; i < trackedFiles.size(); i++) {
        printf("\n========================================\n");
        printf("File: %s (Total snapshots: %zu)\n",
               trackedFiles[i].filePath.c_str(),
               trackedFiles[i].snapshots.size());

        int scanNumber = 1;
        for (const FileRecords& record : trackedFiles[i].snapshots) {
            printf("  [Snapshot %d] Size: %lld bytes | Created: %s | Modified: %s | SHA256 Hash: %s\n",
                   scanNumber,
                   record.sizeInBytes,
                   record.createDate.c_str(),
                   record.modDate.c_str(),
                   record.hash.c_str());
            scanNumber++;
        }
    }
}
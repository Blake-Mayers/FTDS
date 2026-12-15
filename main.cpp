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
#include <unordered_map>
#include <iterator>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <stdlib.h>
#include <vector>
#include <strings.h>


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
void scan(unordered_map<string, TrackedFile>& trackedFiles, bool& baseline);
void printAllFiles(const unordered_map<string, TrackedFile>& trackedFiles, bool alphabetical);
static string formatTimestamp(time_t timestamp);
FileRecords buildFileRecord(const struct stat& stats, const char* path);
void help();

int main(){
    unordered_map<string, TrackedFile> trackedFiles;
    string input;
    bool baseline = true;
    string firstWord;
    string flag;

    bool alphabetical;
    bool validCommand;

    while(true){
        alphabetical = false;
        validCommand = true;
        firstWord = "";

        printf("Please enter a function you would like to perform. You options are listed below:\n1. scan\n2. print (optional -a to print alphabetical)\n3. clear\n4. help\n5. exit\n\n: ");
        if(!getline(cin, input))
            break;
        istringstream iss(input);
        iss >> firstWord;
        if(firstWord == "")
            continue;

        if(firstWord != "print" && firstWord != "scan" && firstWord != "exit" && firstWord != "clear" && firstWord != "help"){
            printf("\nYou didn't enter a valid function.\n\n");
            continue;
        }

        while(iss >> flag){
            if(flag[0] != '-'){
                printf("\nThat is not a valid function.\n\n");
                validCommand = false;
                break;
            }

            if(flag == "-a" && firstWord == "print"){
                alphabetical = true;
            }
            else{
                printf("\n%s is an invalid flag.\n\n", flag.c_str());
                validCommand = false;
                break;
            }
        }

        if(validCommand){
            if(firstWord == "scan"){
                scan(trackedFiles, baseline);
            }
            else if (firstWord == "print"){
                printAllFiles(trackedFiles, alphabetical);
            }
            else if (firstWord == "clear"){
                system("clear");
            }
            else if (firstWord == "help"){
                help();
            }
            else if (firstWord == "exit"){
                break;
            }
        }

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


    file = fopen(path, "rb");
    if(file == NULL)
        return "unavailable";

    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1) {
        EVP_MD_CTX_free(ctx);
        fclose(file);
        return "unavailable";
    }


    else{
        while ((len = fread(buffer, 1, sizeof(buffer), file)) != 0) {
                EVP_DigestUpdate(ctx, buffer, len);
            }
            fclose(file);
        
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
    for (const auto & entry : fs::directory_iterator(startingDirectory, fs::directory_options::skip_permission_denied)){
        if (entry.path().filename().string()[0] == '.')
            continue;
        if (entry.is_symlink())
            continue;
        if (entry.is_regular_file())
            result.push_back(entry.path().string());
        else if (entry.is_directory()){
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

void deletionCheck(unordered_map<string, TrackedFile>& trackedFiles){
    struct stat stats;

    auto iter = trackedFiles.begin();
    while(iter != trackedFiles.end()){
        if (stat(iter->first.c_str(), &stats) != 0) {
            printf("\nFile Deletion detected!\nFile name: '%s'\n", iter->second.filePath.c_str());
            printf("Size: %lld bytes | Created: %s | Modified: %s | SHA256 Hash: %s\n\n",
            iter->second.snapshots.back().sizeInBytes,
            iter->second.snapshots.back().createDate.c_str(),
            iter->second.snapshots.back().modDate.c_str(),
            iter->second.snapshots.back().hash.c_str());
            iter = trackedFiles.erase(iter);
            }
            else{
                iter++;
            }
        }

}


void changeCheck(const TrackedFile& singleFile, unordered_map<string, TrackedFile>& trackedFiles){
    bool nameChange = false;
    struct stat stats;
    if (singleFile.snapshots.size() == 1){
        auto iter = trackedFiles.begin();
        while(iter != trackedFiles.end()){
            if(iter->second.snapshots.back().hash == singleFile.snapshots.back().hash && 
            iter->second.snapshots.back().fileName != singleFile.snapshots.back().fileName &&
            iter->second.snapshots.back().createDate == singleFile.snapshots.back().createDate &&
            iter->second.snapshots.back().modDate == singleFile.snapshots.back().modDate &&
            iter->second.snapshots.back().sizeInBytes == singleFile.snapshots.back().sizeInBytes &&
            stat(iter->first.c_str(), &stats) != 0){

                printf("\nFile Name Changed!\nAll snapshots under the old file name have been added to the new file name snapshots.\nNew File name: '%s', Old File name: '%s'\n", singleFile.filePath.c_str(), iter->second.snapshots.back().fileName.c_str());
                printf("Size: %lld bytes | Created: %s | Modified: %s | SHA256 Hash: %s\n\n",
                singleFile.snapshots.front().sizeInBytes,
                singleFile.snapshots.front().createDate.c_str(),
                singleFile.snapshots.front().modDate.c_str(),
                singleFile.snapshots.front().hash.c_str());
                nameChange = true;
                trackedFiles[singleFile.filePath].snapshots.splice(trackedFiles[singleFile.filePath].snapshots.begin(), iter->second.snapshots);
                iter = trackedFiles.erase(iter);
                break;
                }

            else{
                iter++;
                }
            }

        if (nameChange == false){
            printf("\nNew file path detected!\nFile name: '%s'\n", singleFile.filePath.c_str());
            printf("Size: %lld bytes | Created: %s | Modified: %s | SHA256 Hash: %s\n\n",
            singleFile.snapshots.front().sizeInBytes,
            singleFile.snapshots.front().createDate.c_str(),
            singleFile.snapshots.front().modDate.c_str(),
            singleFile.snapshots.front().hash.c_str());
        }
    }

    else if(singleFile.snapshots.size() >= 2){
        list<FileRecords>::const_reverse_iterator current = singleFile.snapshots.rbegin();
        list<FileRecords>::const_reverse_iterator previous = std::next(current);

        if(current->hash != previous->hash){
            printf("\nFile changed!\nFile name: '%s'\n", singleFile.filePath.c_str());
            printf("Size: %lld bytes | Modified: %s | SHA256 Hash: %s\n\n",
                current->sizeInBytes,
                current->modDate.c_str(),
                current->hash.c_str());
            printf("\n");
        }
    }
}

void scan(unordered_map<string, TrackedFile>& trackedFiles, bool& baseline) {
    struct stat stats;
    vector<string> paths = getPaths("..");


    for (size_t i = 0; i < paths.size(); i++) {
        if (stat(paths[i].c_str(), &stats) == 0) {
            FileRecords snapshot = buildFileRecord(stats, paths[i].c_str());

            // Check if this file path is already in trackedFiles
            if (trackedFiles.find(paths[i]) != trackedFiles.end()){
                    trackedFiles[paths[i]].snapshots.push_back(snapshot);
            }

            // If this is the first time seeing this file, create a new TrackedFile entry
            else{
                TrackedFile newFile;
                newFile.filePath = paths[i];
                newFile.snapshots.push_back(snapshot);
                trackedFiles[paths[i]] = newFile;
            }
            if(!baseline)
                changeCheck(trackedFiles[paths[i]], trackedFiles);
        } else {
            printf("Unable to get file properties.\nPlease check whether '%s' file exists.\n", paths[i].c_str());
        }
    }
    deletionCheck(trackedFiles);
    baseline = false;
    printf("\nScan successful!\n\n");

}

bool compareAlphabetical(const TrackedFile* first, const TrackedFile* second){
    return strcasecmp(first->filePath.c_str(), second->filePath.c_str()) <= 0;
}

void merge(vector<const TrackedFile*> &files, int left, int middle, int right){
    vector<const TrackedFile*> leftSide;
    vector<const TrackedFile*> rightSide;

    for(int i = left; i <= middle; i++)
        leftSide.push_back(files[i]);
    for(int i = middle +1; i <= right; i++)
        rightSide.push_back(files[i]);

    int i = 0;
    int j = 0;
    int k = left;
    while (i < leftSide.size() && j < rightSide.size()){
        if(compareAlphabetical(leftSide[i], rightSide[j])){
            files[k] = leftSide[i];
            k++;
            i++;
            }
        else{
            files[k] = rightSide[j];
            k++;
            j++;
            }
        }

        while(i < leftSide.size()){
            files[k] = leftSide[i];
            k++;
            i++;
            }
        while(j < rightSide.size()){
            files[k] = rightSide[j];
            k++;
            j++;
        }

    
}

void mergeSort(vector<const TrackedFile*> &files, int left, int right) {
    if(left >= right)
        return;
    int middle = (left + right) / 2;
    mergeSort(files, left, middle);
    mergeSort(files, middle+1, right);
    merge(files, left, middle, right);
}


void printAllFiles(const unordered_map<string, TrackedFile>& trackedFiles, bool alphabetical) {
    if (trackedFiles.empty()) {
        printf("\nNo scans recorded yet.\n");
        return;
    }

    if(alphabetical){
        vector<const TrackedFile*> files;
        for (const auto& entry : trackedFiles) {
            files.push_back(&entry.second);
        }
        mergeSort(files, 0, files.size()-1);

    for(int i = 0; i < files.size(); i++){
        printf("\n========================================\n");
        printf("File: %s (Total snapshots: %zu)\n", files[i]->filePath.c_str(), files[i]->snapshots.size());

        int scanNumber = 1;
        for (const FileRecords& record : files[i]->snapshots) {
            // print record details using entry.first and record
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

    else{
        for (const auto& entry : trackedFiles) {
            printf("\n========================================\n");
            printf("File: %s (Total snapshots: %zu)\n", entry.first.c_str(), entry.second.snapshots.size());
            // entry.first is the file path (string)
            // entry.second is the TrackedFile struct

            int scanNumber = 1;
            for (const FileRecords& record : entry.second.snapshots) {
                // print record details using entry.first and record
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
    printf("\n");

}

void help(){
    printf("\nThis program is for educational purposes. It can detect file changes, file name changes, file creations and file deletions.\n\n"
    "Functions and their flags:\n"
    "\tscan: starting from the directory above the one this program is running in it grabs metadata about all files including ones in subdirectories and creates snapshots\n"
    "\t\tFlags: None\n\n"
    "\tprint: prints all file metadata that has been scanned including all snapshot data\n"
    "\t\tFlags:\n"
    "\t\t\t-a: prints file in alphabetical order by file name\n\n"
    "\tclear: clears the terminal of previous output\n"
    "\t\tFlags: None\n\n"
    "\texit: exits the program\n\n");
}
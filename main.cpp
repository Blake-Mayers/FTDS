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
namespace fs = std::filesystem;
using namespace std;

void printFileProperties(const struct stat& stats, const char* path);
vector<string> getPaths(string startingDirectory);
void scan();

struct FileRecords{

};

int main(){
    char path[100];
    struct stat stats;

    char input[100];
    printf("Please enter a function you would like to perform. You options are listed below:\n1. scan\n\n: ");
    scanf("%s", input);

    while(strcmp(input, "exit") != 0){
        if(strcmp(input, "scan") == 0){
            scan();
        }
        printf("\nThat is not a valid funtion.");
        printf("\nPlease enter a function you would like to perform. You options are listed below:\n1. scan\n\n: ");
        scanf("%s", input);

    }












    return 0;

}

static void printTimestamp(const char* label, time_t timestamp) {
    char buffer[64];
    struct tm dt;

    if (localtime_r(&timestamp, &dt) != nullptr && strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &dt) != 0) {
        printf("\n%s: %s", label, buffer);
    } else {
        printf("\n%s: unavailable", label);
    }
}

void printFileProperties(const struct stat& stats, const char* path) {
    printf("\nFile name: %s", path);
    printTimestamp("Modified", stats.st_mtime);

    struct statx birth = {};
    if (statx(AT_FDCWD, path, 0, STATX_BTIME, &birth) == 0 && (birth.stx_mask & STATX_BTIME)) {
        printTimestamp("Created", static_cast<time_t>(birth.stx_btime.tv_sec));
    } else {
        printf("\nCreated: unavailable");
    }

    printf("\n");
}

vector<string> getPaths(string startingDirectory){
    vector<string> result = {};
    for (const auto & entry : fs::directory_iterator(startingDirectory)){
        result.push_back(entry.path().string());
    }
    return result;
}

void scan(){
    struct stat stats;
    
    vector<string> paths = getPaths(".");
    for (int i = 0; i < paths.size(); i++){
        if (stat(paths[i].c_str(), &stats) == 0){
            printFileProperties(stats, paths[i].c_str());
        }
        else{
            printf("Unable to get file properties.\nPlease check whether '%s' file exists.\n", paths[i].c_str());
        }

    }
}
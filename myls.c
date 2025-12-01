#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int parseOptions(int argc, char* argv[], int* options);
int listDirectoryContents(const char* dirpath, int options);
void displayFileInfo(const char* fullpath, const char* filename, struct stat* st, int options);
char getFileTypeChar(mode_t mode);
void getFilePermissions(mode_t mode, char* buffer, size_t bufsize);
void displayFileName(const char* fullpath, const char* filename, struct stat* st, int options);

#define OPT_SHOW_INODE  0x01
#define OPT_SHOW_ALL    0x02
#define OPT_SHOW_LONG   0x04
#define OPT_SHOW_BLOCKS 0x08
#define OPT_APPEND_TYPE 0x10

int main(int argc, char* argv[])
{
    int options = 0;
    if (!parseOptions(argc, argv, &options)) {
        fprintf(stderr, "Usage: %s [-ialFs] [directory]\n", argv[0]);
        return 1;
    }

    const char* directory = ".";
    if (optind < argc) {
        directory = argv[optind];
    }

    if (listDirectoryContents(directory, options) != 0) {
        return 1;
    }

    return 0;
}

int parseOptions(int argc, char* argv[], int* options)
{
    int opt;
    *options = 0;

    while ((opt = getopt(argc, argv, "ialFs")) != -1) {
        switch (opt) {
            case 'i': *options |= OPT_SHOW_INODE;   break;
            case 'a': *options |= OPT_SHOW_ALL; break;
            case 'l': *options |= OPT_SHOW_LONG;    break;
            case 'F': *options |= OPT_APPEND_TYPE;  break;
            case 's': *options |= OPT_SHOW_BLOCKS; break;
            default: return 0; // invalid option
        }
    }
    return 1;
}

int listDirectoryContents(const char* dirpath, int options)
{
    DIR* dirp = opendir(dirpath);
    if (dirp == NULL) {
        perror(dirpath);
        return -1;
    }

    char filepath[BUFSIZ + 1];
    struct stat st;
    struct dirent* entry;

    while ((entry = readdir(dirp)) != NULL) {
        if (!(options & OPT_SHOW_ALL) && entry->d_name[0] == '.') {
            continue;
        }

        // 버퍼 초과 방지용 snprintf 사용
        int ret = snprintf(filepath, sizeof(filepath), "%s/%s", dirpath, entry->d_name);
        if (ret < 0 || ret >= (int)sizeof(filepath)) {
            fprintf(stderr, "Path too long: %s/%s\n", dirpath, entry->d_name);
            continue;
        }

        if (lstat(filepath, &st) < 0) {
            perror(filepath);
            continue;
        }

        displayFileInfo(filepath, entry->d_name, &st, options);
    }
    
    closedir(dirp);
    return 0;
}

void displayFileInfo(const char* fullpath, const char* filename, struct stat* st, int options)
{
    if (options & OPT_SHOW_INODE) {
        printf("%8lu ", st->st_ino);
    }

    if (options & OPT_SHOW_BLOCKS) {
        printf("%5ld ", st->st_blocks);
    }

    char perms[10];
    if (options & OPT_SHOW_LONG) {
        printf("%c", getFileTypeChar(st->st_mode));

        getFilePermissions(st->st_mode, perms, sizeof(perms));
        printf("%s ", perms);

        printf("%3ld ", st->st_nlink);

        struct passwd* pw = getpwuid(st->st_uid);
        struct group* gr = getgrgid(st->st_gid);
        printf("%s %s ", pw ? pw->pw_name : "unknown", gr ? gr->gr_name : "unknown");

        printf("%9ld ", st->st_size);

        // ctime() 문자열 끝의 개행 제거
        char timebuf[20];
        strncpy(timebuf, ctime(&st->st_mtime) + 4, 12);
        timebuf[12] = '\0';
        printf("%s ", timebuf);
    }

    displayFileName(fullpath,filename, st, options);
    
    if (options & OPT_SHOW_LONG)
        printf("\n");
    else
        printf("\t");
}

char getFileTypeChar(mode_t mode)
{
    if  (S_ISDIR(mode)) return 'd';
    if  (S_ISLNK(mode)) return 'l';
    if  (S_ISCHR(mode)) return 'c';
    if  (S_ISBLK(mode)) return 'b';
    if  (S_ISFIFO(mode)) return 'p';
    if  (S_ISSOCK(mode)) return 's';
    return '-';
}

void getFilePermissions(mode_t mode, char* buffer, size_t bufsize)
{
    if (bufsize < 10) {
        if (bufsize > 0) buffer[0] = '\0';
        return;
    }

    strcpy(buffer, "---------");

    for (int i = 0; i < 3; i++) {
        if (mode & (S_IRUSR >> (i * 3))) buffer[i * 3]     = 'r';
        if (mode & (S_IWUSR >> (i * 3))) buffer[i * 3 + 1] = 'w';
        if (mode & (S_IXUSR >> (i * 3))) buffer[i * 3 + 2] = 'x';
    }
}

void displayFileName(const char* fullpath, const char* filename, struct stat* st, int options)
{
    char linkbuf[BUFSIZ];

    printf("%s", filename);

    if ((options & OPT_SHOW_LONG) && S_ISLNK(st->st_mode)) {
        ssize_t len = readlink(fullpath, linkbuf, sizeof(linkbuf) - 1);
        if (len != -1) {
            linkbuf[len] = '\0';
            printf(" -> %s", linkbuf);
        }
    }

    // -F 옵션 처리
    if (options & OPT_APPEND_TYPE) {
        if (S_ISDIR(st->st_mode)) printf("/");
        else if (S_ISLNK(st->st_mode)) printf("@");
        else if (st->st_mode & S_IXUSR) printf("*");
    }
}

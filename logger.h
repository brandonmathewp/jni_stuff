#ifndef Logger_h
#define Logger_h

#include <android/log.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <time.h>
#include <stdarg.h>

#ifdef TAG
#undef TAG
#endif
#ifdef LOGD
#undef LOGD
#endif
#ifdef LOGE
#undef LOGE
#endif
#ifdef LOGI
#undef LOGI
#endif
#ifdef LOGW
#undef LOGW
#endif

#define LOG_DIR_NAME "OnlineLib"
#define LOG_FILE_NAME "latest.log"
#define TAG "XYA MODS"

enum LogType {
    oDEBUG = 3,
    oERROR = 6,
    oINFO  = 4,
    oWARN  = 5
};

static bool is_log_initialized = false;
static char log_path[512];

const char* getPkgName() {
    const char* result;
    FILE* fp = fopen("/proc/self/cmdline", "rb");
    if (!fp)
        return "com.filemanager"; // fallback

    char buf[256];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);

    if (n > 0) {
        buf[n] = '\0';
        result = buf;
    }
	
	return result;
}

inline void InitFileLogging() {
    char dir_path[256];
    sprintf(dir_path, "/storage/emulated/0/Android/data/%s/files/%s/", getPkgName(), LOG_DIR_NAME);
    sprintf(log_path, "%s%s", dir_path, LOG_FILE_NAME);

    struct stat st = {0};
    if (stat(dir_path, &st) == -1) {
        mkdir(dir_path, 0777);
    }

    if (access(log_path, F_OK) != -1) {
        time_t rawtime;
        struct tm * timeinfo;
        char timestamp[80];
        
        time(&rawtime);
        timeinfo = localtime(&rawtime);
        
        if (timeinfo != NULL) {
            strftime(timestamp, 80, "%Y-%m-%d_%H-%M-%S", timeinfo);
            char backup_path[512];
            sprintf(backup_path, "%slog_%s.txt", dir_path, timestamp);
            rename(log_path, backup_path);
        }
    }

    is_log_initialized = true;
}

inline void CustomLog(int priority, const char* tag, const char* fmt, ...) {
    if (!is_log_initialized) {
        InitFileLogging();
    }

    va_list args;
    va_start(args, fmt);
    __android_log_vprint(priority, tag, fmt, args);
    va_end(args);

    FILE *fp = fopen(log_path, "a");
    if (fp) {
        time_t rawtime;
        struct tm * timeinfo;
        char time_str[30];
        time(&rawtime);
        timeinfo = localtime(&rawtime);
        
        if (timeinfo != NULL) {
            strftime(time_str, 30, "%H:%M:%S", timeinfo);
        } else {
            sprintf(time_str, "UNKNOWN");
        }

        const char* prio_str = "DBG";
        if (priority == oERROR) prio_str = "ERR";
        else if (priority == oINFO) prio_str = "INF";
        else if (priority == oWARN) prio_str = "WRN";

        fprintf(fp, "[%s] [%s] [%s]: ", time_str, prio_str, tag);

        va_start(args, fmt);
        vfprintf(fp, fmt, args);
        va_end(args);

        fprintf(fp, "\n");
        fclose(fp);
    }
}

#define LOGD(...) CustomLog(oDEBUG, TAG, __VA_ARGS__)
#define LOGE(...) CustomLog(oERROR, TAG, __VA_ARGS__)
#define LOGI(...) CustomLog(oINFO,  TAG, __VA_ARGS__)
#define LOGW(...) CustomLog(oWARN,  TAG, __VA_ARGS__)

#endif /* Logger_h */


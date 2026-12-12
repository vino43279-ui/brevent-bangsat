#include <jni.h>
#include <string>
#include <unistd.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <android/log.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "zygisk.hpp"

using namespace zygisk;

static bool is_brevent = false;

int (*orig_execve)(const char*, char* const[], char* const[]);
int my_execve(const char* pathname, char* const argv[], char* const envp[]) {
    if (is_brevent) {
        __android_log_print(ANDROID_LOG_INFO, "BreventDeny", "Blocked exec: %s", pathname);
        errno = EACCES;
        return -1;
    }
    return orig_execve(pathname, argv, envp);
}

void* my_exec(JNIEnv* env, jobject clazz, jstring cmd) {
    if (is_brevent) {
        jclass io_ex = env->FindClass("java/io/IOException");
        env->ThrowNew(io_ex, "error=13, Permission denied");
    }
    return nullptr;
}

class BreventModule : public ModuleBase {
public:
    void onLoad(Api *api, JNIEnv *env) override {
        void* libc = dlopen("libc.so", RTLD_NOW);
        if (libc) {
            orig_execve = (int(*)(const char*, char* const[], char* const[]))dlsym(libc, "execve");
            api->pltHookRegister("libc.so", "execve", (void*)my_execve, (void**)&orig_execve);
            api->pltHookCommit();
        }

        JNINativeMethod methods[] = {
            {(char*)"exec", (char*)"(Ljava/lang/String;)Ljava/lang/Process;", (void*)my_exec}
        };
        api->hookJniNativeMethods(env, "java/lang/Runtime", (void**)methods, 1);
    }

    void postAppSpecialize(const AppSpecializeArgs *args) override {
        int fd = open("/proc/self/cmdline", O_RDONLY);
        if (fd >= 0) {
            char buf[256] = {0};
            read(fd, buf, sizeof(buf) - 1);
            close(fd);
            if (strstr(buf, "me.piebridge.brevent") != nullptr) {
                is_brevent = true;
                __android_log_print(ANDROID_LOG_INFO, "BreventDeny", "Active in Brevent.");
            }
        }
    }
};

REGISTER_ZYGISK_MODULE(BreventModule)

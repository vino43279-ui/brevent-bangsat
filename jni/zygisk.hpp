#pragma once
#include <jni.h>
#include <sys/types.h>

namespace zygisk {
    struct Api;
    struct AppSpecializeArgs;
    struct ServerSpecializeArgs;

    class ModuleBase {
    public:
        virtual void onLoad(Api *api, JNIEnv *env) {}
        virtual void preAppSpecialize(AppSpecializeArgs *args) {}
        virtual void postAppSpecialize(const AppSpecializeArgs *args) {}
        virtual void preServerSpecialize(ServerSpecializeArgs *args) {}
        virtual void postServerSpecialize(const ServerSpecializeArgs *args) {}
    };

    struct Api {
        int version;
        void *impl;
        void (*registerModule)(Api *api, ModuleBase *module);
        void (*hookJniNativeMethods)(JNIEnv *env, const char *className, void **methods, int numMethods);
        void (*pltHookRegister)(const char *regex, const char *symbol, void *newFunc, void **oldFunc);
        void (*pltHookCommit)();
    };
}

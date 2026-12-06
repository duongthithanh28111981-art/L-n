#include <jni.h>
#include <dlfcn.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>
#include <pthread.h>
#include <stdio.h>

uintptr_t GetLibBase(const char* libName) {
    void* handle = dlopen(libName, RTLD_NOW);
    if (!handle) return 0;
    Dl_info info;
    if (dladdr(dlsym(handle, "JNI_OnLoad"), &info) && info.dli_fbase) {
        return (uintptr_t)info.dli_fbase;
    }
    return 0;
}

bool PatchMemory(uintptr_t addr, float value) {
    uintptr_t pageSize = sysconf(_SC_PAGESIZE);
    uintptr_t pageStart = addr & ~(pageSize - 1);
    if (mprotect((void*)pageStart, pageSize * 2, PROT_READ | PROT_WRITE | PROT_EXEC) != 0) return false;
    *(float*)addr = value;
    __builtin___clear_cache((char*)addr, (char*)(addr + sizeof(float)));
    return true;
}

void* DragThread(void*) {
    sleep(15); // Đợi game load
    uintptr_t base = GetLibBase("libil2cpp.so");
    if (!base) return nullptr;

    uintptr_t cameraOffset = 0x00A0F3C8; // THAY OFFSET THẬT VÀO ĐÂY
    uintptr_t pitchOffset  = 0xA4;       
    uintptr_t camAddr = base + cameraOffset;
    
    while (true) {
        float currentPitch = *(float*)(camAddr + pitchOffset);
        if (currentPitch > -80.0f) { 
            PatchMemory(camAddr + pitchOffset, currentPitch + 3.0f); // Giật lên 3 độ
        }
        usleep(40000); 
    }
    return nullptr;
}

__attribute__((constructor))
void Load() {
    pthread_t thread;
    pthread_create(&thread, nullptr, DragThread, nullptr);
}

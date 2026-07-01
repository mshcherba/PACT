#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

long get_node0_free_mb() {
    FILE *f = fopen("/sys/devices/system/node/node0/meminfo", "r");
    if (!f) return 0;
    char line[256];
    long free_kb = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "MemFree:")) {
            sscanf(line, "Node 0 MemFree: %ld kB", &free_kb);
            break;
        }
    }
    fclose(f);
    return free_kb / 1024;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <target_free_mb>\n", argv[0]);
        return 1;
    }
    long target_free = atol(argv[1]);
    size_t chunk_size = 10 * 1024 * 1024; // 10MB chunks
    long allocated = 0;

    printf("Starting memhog. Target Node 0 free: %ld MB\n", target_free);
    while (get_node0_free_mb() > target_free + 10) { // +10MB safety margin
        void *ptr = mmap(NULL, chunk_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_POPULATE, -1, 0);
        if (ptr == MAP_FAILED) {
            fprintf(stderr, "Error: mmap failed.\n");
            exit(1);
        }
        if (mlock(ptr, chunk_size) != 0) {
            fprintf(stderr, "Error: mlock failed.\n");
            exit(1);
        }
        memset(ptr, 1, chunk_size);
        allocated += 10;
    }
    
    printf("Hogged %ld MB. Node 0 free is now %ld MB. Sleeping forever...\n", allocated, get_node0_free_mb());
    fflush(stdout);
    while (1) {
        sleep(3600);
    }
    return 0;
}

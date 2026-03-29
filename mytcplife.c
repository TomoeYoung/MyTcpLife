#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <bpf/libbpf.h>
#include <bpf/bpf.h>
#include <sys/resource.h>
#include <arpa/inet.h>
#include "mytcplife.skel.h"


static volatile int exiting = 0;

void sig_handler(int sig) {
    exiting = 1;
}

struct tcp_event {
    unsigned int pid;
    unsigned int saddr;
    unsigned int daddr;
    unsigned short sport;
    unsigned short dport;
    char comm[16];
};

void handle_event(void *ctx, int cpu, void *data, __u32 data_sz) {
    struct tcp_event *e = (struct tcp_event *)data;

    char s_str[INET_ADDRSTRLEN];
    char d_str[INET_ADDRSTRLEN];

    struct in_addr src = { .s_addr = e->saddr };
    struct in_addr dst = { .s_addr = e->daddr };

    inet_ntop(AF_INET, &src, s_str, sizeof(s_str));
    inet_ntop(AF_INET, &dst, d_str, sizeof(d_str));

    printf("PID: %d [%s] | %s:%u -> %s:%u\n",
           e->pid, e->comm,
           s_str, e->sport,
           d_str, ntohs(e->dport));
}
    
int main(int argc, char **argv) {
    struct mytcplife_bpf *skel;
    struct perf_buffer *pb = NULL;
    int err;
    
    struct rlimit rlim = {
        .rlim_cur = 1024 * 1024 * 1024,
        .rlim_max = 1024 * 1024 * 1024,
    };
    setrlimit(RLIMIT_MEMLOCK, &rlim);
    
    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);
    
    skel = mytcplife_bpf__open();
    if (!skel) {
        fprintf(stderr, "Failed to open BPF skeleton\n");
        return 1;
    }
    
    err = mytcplife_bpf__load(skel);
    if (err) {
        fprintf(stderr, "Failed to load BPF skeleton: %d\n", err);
        goto cleanup;
    }
    
    err = mytcplife_bpf__attach(skel);
    if (err) {
        fprintf(stderr, "Failed to attach BPF skeleton: %d\n", err);
        goto cleanup;
    }
    
    printf("Tracing TCP connections... Press Ctrl-C to stop.\n");
    printf("================================================\n");
    
    pb = perf_buffer__new(bpf_map__fd(skel->maps.events), 64,
                          handle_event, NULL, NULL, NULL);
    if (!pb) {
        fprintf(stderr, "Failed to create perf buffer\n");
        goto cleanup;
    }
    
    while (!exiting) {
        err = perf_buffer__poll(pb, 100);
        if (err < 0 && err != -EINTR) {
            fprintf(stderr, "Error polling perf buffer: %d\n", err);
            break;
        }
    }
    
cleanup:
    perf_buffer__free(pb);
    mytcplife_bpf__destroy(skel);
    return 0;
}

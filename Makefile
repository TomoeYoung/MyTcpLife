APP = mytcplife

CLANG = clang
CC = gcc
BPFTOOL = bpftool

LIBBPF_LIBS = -lbpf -lelf -lz
INCLUDES = -I. -I/usr/include/x86_64-linux-gnu

BPF_CFLAGS = -g -O2 -target bpf -D__TARGET_ARCH_x86
USER_CFLAGS = -g -O2 -Wall

BPF_OBJ = $(APP).bpf.o
BPF_C = $(APP).bpf.c
SKEL_H = $(APP).skel.h
USER_C = $(APP).c

.PHONY: all clean run

.DELETE_ON_ERROR:

all: $(APP)

vmlinux.h:
	@echo "Generating vmlinux.h..."
	$(BPFTOOL) btf dump file /sys/kernel/btf/vmlinux format c > vmlinux.h

$(BPF_OBJ): $(BPF_C) vmlinux.h
	@echo "Compiling BPF program..."
	$(CLANG) $(BPF_CFLAGS) $(INCLUDES) -c $(BPF_C) -o $(BPF_OBJ)

$(SKEL_H): $(BPF_OBJ)
	@echo "Generating skeleton..."
	$(BPFTOOL) gen skeleton $(BPF_OBJ) > $(SKEL_H)

$(APP): $(USER_C) $(SKEL_H)
	@echo "Building user-space application..."
	$(CC) $(USER_CFLAGS) $(INCLUDES) $(USER_C) $(LIBBPF_LIBS) -o $(APP)

clean:
	@echo "Cleaning up..."
	rm -rf $(APP) $(BPF_OBJ) $(SKEL_H) vmlinux.h
	rm -rf *.o.tmp *.skel.h.tmp  
	rm -rf .output           

run: $(APP)
	sudo ./$(APP)

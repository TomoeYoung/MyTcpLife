# MyTcpLife — eBPF TCP Connection Tracer

`MyTcpLife` — это небольшой учебный проект на **eBPF + libbpf**, который отслеживает TCP-подключения в Linux и выводит информацию о соединении в консоль в реальном времени.
Написан был для ядра 6.18.9+kali-amd64, так как стандартный tcplife-bpfcc выдавал ошибку при попытку запуска.
Проект использует `kprobe` на `tcp_connect`, получает данные из `struct sock` в ядре и передаёт их в userspace через `perf buffer`.

## Что умеет

- отслеживает новые TCP connect-события;
- показывает **PID** процесса;
- показывает **имя процесса** (`comm`);
- выводит **source / destination IPv4-адреса**;
- выводит **source / destination порты**;
- работает через **libbpf skeleton**.

Пример вывода:

```bash
Tracing TCP connections... Press Ctrl-C to stop.
================================================
PID: 1823 [curl] | 192.168.1.10:47236 -> 142.250.74.78:443
PID: 2041 [python3] | 127.0.0.1:53342 -> 127.0.0.1:8000
```

## Стек

- **C**
- **eBPF**
- **libbpf**
- **clang**
- **bpftool**
- **Linux BTF** (`/sys/kernel/btf/vmlinux`)

## Структура проекта

```text
.
├── Makefile          # сборка BPF-части и userspace приложения
├── mytcplife.bpf.c   # eBPF-программа, работающая в kernel space
└── mytcplife.c       # userspace loader + чтение perf buffer
```

## Как это работает

### 1. eBPF-программа (`mytcplife.bpf.c`)

- цепляется к `kprobe/tcp_connect`;
- получает указатель на `struct sock *sk`;
- читает через `BPF_CORE_READ`:
  - source address,
  - destination address,
  - source port,
  - destination port;
- получает текущий PID и имя процесса;
- отправляет событие в userspace через `bpf_perf_event_output()`.

### 2. Userspace-программа (`mytcplife.c`)

- загружает и attach'ит BPF skeleton;
- создаёт `perf_buffer`;
- читает события из kernel space;
- конвертирует IPv4-адреса в строковый вид через `inet_ntop()`;
- выводит данные в stdout.

## Требования

Для сборки и запуска нужны:

- Linux с поддержкой **eBPF**;
- доступный BTF-файл: `/sys/kernel/btf/vmlinux`;
- `clang`;
- `gcc`;
- `make`;
- `bpftool`;
- `libbpf`;
- `libelf`;
- `zlib`;
- root / sudo для запуска.

### Пример установки зависимостей (Debian / Ubuntu / Kali)

```bash
sudo apt update
sudo apt install -y clang gcc make bpftool libbpf-dev libelf-dev zlib1g-dev
```

## Сборка

```bash
make
```

Во время сборки:

1. генерируется `vmlinux.h` из BTF;
2. компилируется `mytcplife.bpf.c` в BPF object;
3. создаётся `mytcplife.skel.h` через `bpftool gen skeleton`;
4. собирается userspace-приложение `mytcplife`.

## Запуск

```bash
sudo ./mytcplife
```

или через Makefile:

```bash
make run
```

Остановка:

```bash
Ctrl+C
```

## Очистка артефактов сборки

```bash
make clean
```

## Выходные данные

Каждая строка имеет формат:

```text
PID: <pid> [<process_name>] | <src_ip>:<src_port> -> <dst_ip>:<dst_port>
```

Пример:

```text
PID: 1823 [curl] | 10.0.2.15:50124 -> 1.1.1.1:443
```

## Makefile

В проекте предусмотрены основные цели:

```bash
make       # полная сборка
make run   # запуск через sudo
make clean # очистка
```

Этот репозиторий хорошо подходит как:

- пример работы с **libbpf skeleton**;
- стартовая точка для написания собственных Linux observability-инструментов.


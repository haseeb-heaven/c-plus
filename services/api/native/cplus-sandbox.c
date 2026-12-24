/* OS-enforced sandbox for one native C+ program on Linux.
 *
 * The launcher enters an unprivileged user namespace (host uid mapped to 65534
 * inside), then a mount, network, PID, IPC and UTS namespace. It builds a new
 * root from a tmpfs that contains only the request workspace, read-only loader
 * libraries and device nodes, pivots into it, applies kernel rlimits, installs
 * a seccomp denylist for network and escape syscalls, drops capabilities and
 * execs the program as PID 1 of the new PID namespace. Any setup failure exits
 * 125 and writes the reason to the status pipe (fd 3), so the caller can fail
 * closed instead of running the program outside the boundary.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/audit.h>
#include <linux/capability.h>
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <sched.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#ifndef SECCOMP_RET_KILL_PROCESS
#define SECCOMP_RET_KILL_PROCESS SECCOMP_RET_KILL
#endif
#ifndef CLONE_NEWTIME
#define CLONE_NEWTIME 0x00000080
#endif

#if defined(__x86_64__)
#define SANDBOX_AUDIT_ARCH AUDIT_ARCH_X86_64
#elif defined(__aarch64__)
#define SANDBOX_AUDIT_ARCH AUDIT_ARCH_AARCH64
#else
#error "cplus-sandbox supports x86_64 and aarch64 Linux"
#endif

#define INNER_UID 65534
#define INNER_GID 65534
#define MAX_FILTER 384
#define MAX_ARGS 256
#define SECCOMP_DENYLIST 0
#define SECCOMP_ALLOWLIST 1
#define READY_MARKER "cplus-sandbox: ready\n"

static int status_fd = -1;
static int seccomp_mode = SECCOMP_DENYLIST;
static int cgroup_parent_fd = -1;
static char cgroup_name[64];

static void write_all(int fd, const char *buf, size_t len) {
    size_t offset = 0;
    while (offset < len) {
        ssize_t written = write(fd, buf + offset, len - offset);
        if (written <= 0) break;
        offset += (size_t)written;
    }
}

static void report(const char *what) {
    char buf[320];
    int n = snprintf(buf, sizeof(buf), "cplus-sandbox: %s: %s\n", what, strerror(errno));
    if (n > 0) {
        if (status_fd >= 0) write_all(status_fd, buf, (size_t)n);
        write_all(2, buf, (size_t)n);
    }
}

static void cleanup_cgroup(void) {
    if (cgroup_parent_fd >= 0 && cgroup_name[0] != '\0') {
        (void)unlinkat(cgroup_parent_fd, cgroup_name, AT_REMOVEDIR);
        cgroup_name[0] = '\0';
    }
}

static void die(const char *what) {
    cleanup_cgroup();
    report(what);
    _exit(125);
}

static void write_ready(void) {
    if (status_fd >= 0) write_all(status_fd, READY_MARKER, sizeof(READY_MARKER) - 1);
}

static int write_file_at(int dirfd, const char *name, const char *text) {
    int fd = openat(dirfd, name, O_WRONLY | O_CLOEXEC);
    if (fd < 0) return -1;
    size_t len = strlen(text);
    ssize_t written = write(fd, text, len);
    int saved = errno;
    close(fd);
    errno = saved;
    if (written != (ssize_t)len) {
        if (errno == 0) errno = EIO;
        return -1;
    }
    return 0;
}

static void setup_cgroup(const char *root, long resident_kb, long nproc) {
    if (root == NULL) return;
    int pfd = open(root, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (pfd < 0) die("open cgroup root");
    int controllers_fd = openat(pfd, "cgroup.controllers", O_RDONLY | O_CLOEXEC);
    if (controllers_fd < 0) {
        close(pfd);
        die("open cgroup.controllers");
    }
    char controllers[512];
    ssize_t got = read(controllers_fd, controllers, sizeof(controllers) - 1);
    close(controllers_fd);
    if (got <= 0) {
        close(pfd);
        errno = EINVAL;
        die("read cgroup.controllers");
    }
    controllers[got] = '\0';
    int has_memory = strstr(controllers, "memory") != NULL;
    int has_pids = strstr(controllers, "pids") != NULL;
    int has_cpu = strstr(controllers, "cpu") != NULL;
    if (!has_memory || !has_pids) {
        close(pfd);
        errno = ENOTSUP;
        die("cgroup v2 memory/pids controller unavailable");
    }
    if (write_file_at(pfd, "cgroup.subtree_control", has_cpu ? "+memory +pids +cpu" : "+memory +pids") < 0) {
        close(pfd);
        die("write cgroup.subtree_control");
    }
    snprintf(cgroup_name, sizeof(cgroup_name), "cplus-sandbox-%ld", (long)getpid());
    if (mkdirat(pfd, cgroup_name, 0755) < 0) {
        close(pfd);
        die("mkdir cgroup");
    }
    cgroup_parent_fd = pfd;
    int cg = openat(pfd, cgroup_name, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (cg < 0) die("open cgroup child");
    char value[64];
    if (resident_kb > 0) {
        snprintf(value, sizeof(value), "%ld", resident_kb * 1024);
        if (write_file_at(cg, "memory.max", value) < 0) die("write memory.max");
        (void)write_file_at(cg, "memory.swap.max", "0");
    }
    if (nproc > 0) {
        snprintf(value, sizeof(value), "%ld", nproc + 4);
        if (write_file_at(cg, "pids.max", value) < 0) die("write pids.max");
    }
    if (has_cpu && write_file_at(cg, "cpu.max", "100000 100000") < 0) die("write cpu.max");
    close(cg);
}

static void cgroup_attach(pid_t pid) {
    int cg = openat(cgroup_parent_fd, cgroup_name, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (cg < 0) die("open cgroup child");
    char pid_text[32];
    snprintf(pid_text, sizeof(pid_text), "%ld", (long)pid);
    if (write_file_at(cg, "cgroup.procs", pid_text) < 0) {
        close(cg);
        die("write cgroup.procs");
    }
    close(cg);
}

static void write_proc(const char *path, const char *text) {
    int fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd < 0) die(path);
    size_t len = strlen(text);
    if (write(fd, text, len) != (ssize_t)len) {
        close(fd);
        die(path);
    }
    close(fd);
}

static void enter_user_namespace(void) {
    uid_t outer_uid = getuid();
    gid_t outer_gid = getgid();
    if (unshare(CLONE_NEWUSER) < 0) die("unshare(CLONE_NEWUSER)");
    write_proc("/proc/self/setgroups", "deny");
    char map[64];
    snprintf(map, sizeof(map), "%d %u 1\n", INNER_UID, (unsigned)outer_uid);
    write_proc("/proc/self/uid_map", map);
    snprintf(map, sizeof(map), "%d %u 1\n", INNER_GID, (unsigned)outer_gid);
    write_proc("/proc/self/gid_map", map);
    if (unshare(CLONE_NEWNS | CLONE_NEWNET | CLONE_NEWPID | CLONE_NEWIPC | CLONE_NEWUTS) < 0)
        die("unshare(namespaces)");
    if (mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL) < 0) die("make mounts private");
}

static void mkdir_in(const char *root, const char *rel, mode_t mode) {
    char path[512];
    if (snprintf(path, sizeof(path), "%s%s", root, rel) >= (int)sizeof(path)) die("path too long");
    if (mkdir(path, mode) < 0 && errno != EEXIST) die("mkdir root layout");
}

static void bind_into(const char *root, const char *source, const char *rel, int readonly) {
    struct stat st;
    if (stat(source, &st) < 0) {
        if (errno == ENOENT) return;
        die("stat bind source");
    }
    char target[512];
    if (snprintf(target, sizeof(target), "%s%s", root, rel) >= (int)sizeof(target)) die("path too long");
    if (access(target, F_OK) != 0) {
        if (S_ISDIR(st.st_mode)) {
            if (mkdir(target, 0755) < 0 && errno != EEXIST) die("mkdir bind target");
        } else {
            int fd = open(target, O_CREAT | O_WRONLY | O_CLOEXEC, 0644);
            if (fd < 0) die("create bind target");
            close(fd);
        }
    }
    unsigned long flags = MS_BIND | MS_REC;
    if (mount(source, target, NULL, flags, NULL) < 0) die("bind mount");
    if (readonly && mount(NULL, target, NULL, MS_REMOUNT | MS_BIND | MS_RDONLY, NULL) < 0)
        die("remount read-only");
}

static void build_root(const char *workspace) {
    char root[] = "/tmp/cplus-sandbox-root-XXXXXX";
    if (mkdtemp(root) == NULL) die("mkdtemp");
    const char *base = strrchr(root, '/');
    base = base == NULL ? root : base + 1;
    int tmp_fd = open("/tmp", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (tmp_fd < 0) die("open /tmp");
    if (mount("tmpfs", root, "tmpfs", MS_NOSUID | MS_NODEV, "mode=0755,size=16m,nr_inodes=4096") < 0)
        die("mount tmpfs root");
    mkdir_in(root, "/work", 0755);
    mkdir_in(root, "/tmp", 0777);
    mkdir_in(root, "/dev", 0755);
    mkdir_in(root, "/proc", 0555);
    mkdir_in(root, "/proc/self", 0555);
    char exe_link[512];
    if (snprintf(exe_link, sizeof(exe_link), "%s/proc/self/exe", root) >= (int)sizeof(exe_link)) die("path too long");
    if (symlink("/work/program", exe_link) < 0 && errno != EEXIST) die("symlink /proc/self/exe");
    mkdir_in(root, "/lib", 0755);
    mkdir_in(root, "/lib64", 0755);
    mkdir_in(root, "/usr", 0755);
    mkdir_in(root, "/usr/lib", 0755);
    mkdir_in(root, "/usr/lib64", 0755);
    mkdir_in(root, "/.oldroot", 0700);

    if (workspace != NULL) {
        char target[512];
        snprintf(target, sizeof(target), "%s/work", root);
        if (mount(workspace, target, NULL, MS_BIND | MS_REC, NULL) < 0) die("bind workspace");
    }
    bind_into(root, "/lib", "/lib", 1);
    bind_into(root, "/lib64", "/lib64", 1);
    bind_into(root, "/usr/lib", "/usr/lib", 1);
    bind_into(root, "/usr/lib64", "/usr/lib64", 1);
    bind_into(root, "/dev/null", "/dev/null", 0);
    bind_into(root, "/dev/zero", "/dev/zero", 0);
    bind_into(root, "/dev/urandom", "/dev/urandom", 0);
    bind_into(root, "/dev/random", "/dev/random", 0);

    if (chdir(root) < 0) die("chdir root");
    if (syscall(SYS_pivot_root, ".", ".oldroot") < 0) die("pivot_root");
    if (chdir("/") < 0) die("chdir /");
    if (umount2("/.oldroot", MNT_DETACH) < 0) die("detach old root");
    if (rmdir("/.oldroot") < 0) die("rmdir old root");
    if (tmp_fd >= 0) {
        (void)unlinkat(tmp_fd, base, AT_REMOVEDIR);
        close(tmp_fd);
    }
}

static void set_limit_range(int resource, rlim_t soft, rlim_t hard, const char *name) {
    if (soft == (rlim_t)-1) return;
    struct rlimit limit = {soft, hard};
    if (setrlimit(resource, &limit) < 0) die(name);
}

static void set_limit(int resource, rlim_t value, const char *name) {
    set_limit_range(resource, value, value, name);
}

static void apply_limits(long cpu_sec, long mem_kb, long file_bytes, long nproc) {
    set_limit(RLIMIT_CORE, 0, "RLIMIT_CORE");
    if (cpu_sec > 0) set_limit_range(RLIMIT_CPU, (rlim_t)cpu_sec, (rlim_t)cpu_sec + 2, "RLIMIT_CPU");
    if (mem_kb > 0) set_limit(RLIMIT_AS, (rlim_t)mem_kb * 1024, "RLIMIT_AS");
    if (file_bytes > 0) set_limit(RLIMIT_FSIZE, (rlim_t)file_bytes, "RLIMIT_FSIZE");
    if (nproc > 0) set_limit(RLIMIT_NPROC, (rlim_t)nproc + 4, "RLIMIT_NPROC");
}

static void drop_capabilities(void) {
    struct __user_cap_header_struct header;
    struct __user_cap_data_struct data[2];
    memset(&header, 0, sizeof(header));
    memset(data, 0, sizeof(data));
    header.version = _LINUX_CAPABILITY_VERSION_3;
    header.pid = 0;
    if (syscall(SYS_capset, &header, data) < 0) die("capset");
    if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) < 0) die("no_new_privs");
}

static void emit(struct sock_filter *filter, int *len, unsigned short code, unsigned char jt, unsigned char jf, unsigned int k) {
    if (*len >= MAX_FILTER) die("seccomp filter overflow");
    filter[*len].code = code;
    filter[*len].jt = jt;
    filter[*len].jf = jf;
    filter[*len].k = k;
    (*len)++;
}

static void emit_check_arch(struct sock_filter *filter, int *len) {
    emit(filter, len, BPF_LD | BPF_W | BPF_ABS, 0, 0, (unsigned int)offsetof(struct seccomp_data, arch));
    emit(filter, len, BPF_JMP | BPF_JEQ | BPF_K, 1, 0, SANDBOX_AUDIT_ARCH);
    emit(filter, len, BPF_RET | BPF_K, 0, 0, SECCOMP_RET_KILL_PROCESS);
}

static void emit_check_nr(struct sock_filter *filter, int *len) {
    emit(filter, len, BPF_LD | BPF_W | BPF_ABS, 0, 0, (unsigned int)offsetof(struct seccomp_data, nr));
}

static void emit_clone_guard(struct sock_filter *filter, int *len) {
    unsigned int namespace_flags = CLONE_NEWNS | CLONE_NEWUTS | CLONE_NEWIPC | CLONE_NEWUSER |
                                   CLONE_NEWPID | CLONE_NEWNET | CLONE_NEWCGROUP | CLONE_NEWTIME;
    emit(filter, len, BPF_JMP | BPF_JEQ | BPF_K, 0, 4, __NR_clone);
    emit(filter, len, BPF_LD | BPF_W | BPF_ABS, 0, 0, (unsigned int)offsetof(struct seccomp_data, args[0]));
    emit(filter, len, BPF_ALU | BPF_AND | BPF_K, 0, 0, namespace_flags);
    emit(filter, len, BPF_JMP | BPF_JEQ | BPF_K, 1, 0, 0);
    emit(filter, len, BPF_RET | BPF_K, 0, 0, SECCOMP_RET_ERRNO | (EPERM & SECCOMP_RET_DATA));
}

static void emit_clone_guard_allowlist(struct sock_filter *filter, int *len) {
    unsigned int namespace_flags = CLONE_NEWNS | CLONE_NEWUTS | CLONE_NEWIPC | CLONE_NEWUSER |
                                   CLONE_NEWPID | CLONE_NEWNET | CLONE_NEWCGROUP | CLONE_NEWTIME;
    emit(filter, len, BPF_JMP | BPF_JEQ | BPF_K, 0, 5, __NR_clone);
    emit(filter, len, BPF_LD | BPF_W | BPF_ABS, 0, 0, (unsigned int)offsetof(struct seccomp_data, args[0]));
    emit(filter, len, BPF_ALU | BPF_AND | BPF_K, 0, 0, namespace_flags);
    emit(filter, len, BPF_JMP | BPF_JEQ | BPF_K, 0, 1, 0);
    emit(filter, len, BPF_RET | BPF_K, 0, 0, SECCOMP_RET_ALLOW);
    emit(filter, len, BPF_RET | BPF_K, 0, 0, SECCOMP_RET_ERRNO | (EPERM & SECCOMP_RET_DATA));
}

static void emit_clone3_enosys(struct sock_filter *filter, int *len) {
    emit(filter, len, BPF_JMP | BPF_JEQ | BPF_K, 0, 1, __NR_clone3);
    emit(filter, len, BPF_RET | BPF_K, 0, 0, SECCOMP_RET_ERRNO | (ENOSYS & SECCOMP_RET_DATA));
}

static void emit_install(struct sock_filter *filter, int len) {
    struct sock_fprog program;
    program.len = (unsigned short)len;
    program.filter = filter;
    if (prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &program) < 0) die("seccomp filter");
}

static void install_seccomp_denylist(void) {
    struct sock_filter filter[MAX_FILTER];
    int len = 0;
    emit_check_arch(filter, &len);
    emit_check_nr(filter, &len);

    int denied[128];
    int count = 0;
#define DENY_NR(nr) do { if (count < (int)(sizeof(denied) / sizeof(denied[0]))) denied[count++] = (nr); } while (0)
#ifdef __NR_socket
    DENY_NR(__NR_socket);
#endif
#ifdef __NR_socketpair
    DENY_NR(__NR_socketpair);
#endif
#ifdef __NR_connect
    DENY_NR(__NR_connect);
#endif
#ifdef __NR_bind
    DENY_NR(__NR_bind);
#endif
#ifdef __NR_listen
    DENY_NR(__NR_listen);
#endif
#ifdef __NR_accept
    DENY_NR(__NR_accept);
#endif
#ifdef __NR_accept4
    DENY_NR(__NR_accept4);
#endif
#ifdef __NR_sendto
    DENY_NR(__NR_sendto);
#endif
#ifdef __NR_recvfrom
    DENY_NR(__NR_recvfrom);
#endif
#ifdef __NR_sendmsg
    DENY_NR(__NR_sendmsg);
#endif
#ifdef __NR_recvmsg
    DENY_NR(__NR_recvmsg);
#endif
#ifdef __NR_sendmmsg
    DENY_NR(__NR_sendmmsg);
#endif
#ifdef __NR_recvmmsg
    DENY_NR(__NR_recvmmsg);
#endif
#ifdef __NR_shutdown
    DENY_NR(__NR_shutdown);
#endif
#ifdef __NR_getsockname
    DENY_NR(__NR_getsockname);
#endif
#ifdef __NR_getpeername
    DENY_NR(__NR_getpeername);
#endif
#ifdef __NR_setsockopt
    DENY_NR(__NR_setsockopt);
#endif
#ifdef __NR_getsockopt
    DENY_NR(__NR_getsockopt);
#endif
#ifdef __NR_socketcall
    DENY_NR(__NR_socketcall);
#endif
#ifdef __NR_mount
    DENY_NR(__NR_mount);
#endif
#ifdef __NR_umount
    DENY_NR(__NR_umount);
#endif
#ifdef __NR_umount2
    DENY_NR(__NR_umount2);
#endif
#ifdef __NR_pivot_root
    DENY_NR(__NR_pivot_root);
#endif
#ifdef __NR_chroot
    DENY_NR(__NR_chroot);
#endif
#ifdef __NR_open_tree
    DENY_NR(__NR_open_tree);
#endif
#ifdef __NR_move_mount
    DENY_NR(__NR_move_mount);
#endif
#ifdef __NR_fsopen
    DENY_NR(__NR_fsopen);
#endif
#ifdef __NR_fsconfig
    DENY_NR(__NR_fsconfig);
#endif
#ifdef __NR_fsmount
    DENY_NR(__NR_fsmount);
#endif
#ifdef __NR_fspick
    DENY_NR(__NR_fspick);
#endif
#ifdef __NR_mount_setattr
    DENY_NR(__NR_mount_setattr);
#endif
#ifdef __NR_mknod
    DENY_NR(__NR_mknod);
#endif
#ifdef __NR_mknodat
    DENY_NR(__NR_mknodat);
#endif
#ifdef __NR_unshare
    DENY_NR(__NR_unshare);
#endif
#ifdef __NR_setns
    DENY_NR(__NR_setns);
#endif
#ifdef __NR_ptrace
    DENY_NR(__NR_ptrace);
#endif
#ifdef __NR_process_vm_readv
    DENY_NR(__NR_process_vm_readv);
#endif
#ifdef __NR_process_vm_writev
    DENY_NR(__NR_process_vm_writev);
#endif
#ifdef __NR_process_madvise
    DENY_NR(__NR_process_madvise);
#endif
#ifdef __NR_pidfd_getfd
    DENY_NR(__NR_pidfd_getfd);
#endif
#ifdef __NR_kcmp
    DENY_NR(__NR_kcmp);
#endif
#ifdef __NR_quotactl_fd
    DENY_NR(__NR_quotactl_fd);
#endif
#ifdef __NR_kexec_load
    DENY_NR(__NR_kexec_load);
#endif
#ifdef __NR_kexec_file_load
    DENY_NR(__NR_kexec_file_load);
#endif
#ifdef __NR_init_module
    DENY_NR(__NR_init_module);
#endif
#ifdef __NR_finit_module
    DENY_NR(__NR_finit_module);
#endif
#ifdef __NR_delete_module
    DENY_NR(__NR_delete_module);
#endif
#ifdef __NR_reboot
    DENY_NR(__NR_reboot);
#endif
#ifdef __NR_swapon
    DENY_NR(__NR_swapon);
#endif
#ifdef __NR_swapoff
    DENY_NR(__NR_swapoff);
#endif
#ifdef __NR_syslog
    DENY_NR(__NR_syslog);
#endif
#ifdef __NR_acct
    DENY_NR(__NR_acct);
#endif
#ifdef __NR_quotactl
    DENY_NR(__NR_quotactl);
#endif
#ifdef __NR_keyctl
    DENY_NR(__NR_keyctl);
#endif
#ifdef __NR_add_key
    DENY_NR(__NR_add_key);
#endif
#ifdef __NR_request_key
    DENY_NR(__NR_request_key);
#endif
#ifdef __NR_open_by_handle_at
    DENY_NR(__NR_open_by_handle_at);
#endif
#ifdef __NR_bpf
    DENY_NR(__NR_bpf);
#endif
#ifdef __NR_perf_event_open
    DENY_NR(__NR_perf_event_open);
#endif
#ifdef __NR_userfaultfd
    DENY_NR(__NR_userfaultfd);
#endif
#ifdef __NR_fanotify_init
    DENY_NR(__NR_fanotify_init);
#endif
#ifdef __NR_io_uring_setup
    DENY_NR(__NR_io_uring_setup);
#endif
#ifdef __NR_io_uring_enter
    DENY_NR(__NR_io_uring_enter);
#endif
#ifdef __NR_io_uring_register
    DENY_NR(__NR_io_uring_register);
#endif
#ifdef __NR_sethostname
    DENY_NR(__NR_sethostname);
#endif
#ifdef __NR_setdomainname
    DENY_NR(__NR_setdomainname);
#endif
#ifdef __NR_syscall
    DENY_NR(__NR_syscall);
#endif
#undef DENY_NR

    for (int i = 0; i < count; i++) {
        emit(filter, &len, BPF_JMP | BPF_JEQ | BPF_K, 0, 1, (unsigned int)denied[i]);
        emit(filter, &len, BPF_RET | BPF_K, 0, 0, SECCOMP_RET_ERRNO | (EPERM & SECCOMP_RET_DATA));
    }
#ifdef __NR_clone
    emit_clone_guard(filter, &len);
#endif
#ifdef __NR_clone3
    emit_clone3_enosys(filter, &len);
#endif
    emit(filter, &len, BPF_RET | BPF_K, 0, 0, SECCOMP_RET_ALLOW);
    emit_install(filter, len);
}

static void allow_nr(struct sock_filter *filter, int *len, int *count, unsigned int nr) {
    (void)count;
    emit(filter, len, BPF_JMP | BPF_JEQ | BPF_K, 0, 1, nr);
    emit(filter, len, BPF_RET | BPF_K, 0, 0, SECCOMP_RET_ALLOW);
}

static void install_seccomp_allowlist(void) {
    struct sock_filter filter[MAX_FILTER];
    int len = 0;
    int count = 0;
    emit_check_arch(filter, &len);
    emit_check_nr(filter, &len);
#ifdef __NR_clone3
    emit_clone3_enosys(filter, &len);
#endif
#ifdef __NR_clone
    emit_clone_guard_allowlist(filter, &len);
#endif
#define ALLOW_NR(nr) allow_nr(filter, &len, &count, (unsigned int)(nr))
    ALLOW_NR(__NR_read);
    ALLOW_NR(__NR_write);
    ALLOW_NR(__NR_close);
    ALLOW_NR(__NR_openat);
#ifdef __NR_open
    ALLOW_NR(__NR_open);
#endif
#ifdef __NR_openat2
    ALLOW_NR(__NR_openat2);
#endif
    ALLOW_NR(__NR_fstat);
    ALLOW_NR(__NR_newfstatat);
#ifdef __NR_stat
    ALLOW_NR(__NR_stat);
#endif
#ifdef __NR_lstat
    ALLOW_NR(__NR_lstat);
#endif
#ifdef __NR_statx
    ALLOW_NR(__NR_statx);
#endif
    ALLOW_NR(__NR_lseek);
    ALLOW_NR(__NR_pread64);
#ifdef __NR_pwrite64
    ALLOW_NR(__NR_pwrite64);
#endif
    ALLOW_NR(__NR_readv);
    ALLOW_NR(__NR_writev);
    ALLOW_NR(__NR_mmap);
    ALLOW_NR(__NR_mprotect);
    ALLOW_NR(__NR_munmap);
    ALLOW_NR(__NR_mremap);
    ALLOW_NR(__NR_madvise);
    ALLOW_NR(__NR_brk);
    ALLOW_NR(__NR_rt_sigaction);
    ALLOW_NR(__NR_rt_sigprocmask);
    ALLOW_NR(__NR_rt_sigreturn);
    ALLOW_NR(__NR_sigaltstack);
    ALLOW_NR(__NR_ioctl);
    ALLOW_NR(__NR_access);
    ALLOW_NR(__NR_faccessat);
#ifdef __NR_faccessat2
    ALLOW_NR(__NR_faccessat2);
#endif
#ifdef __NR_pipe
    ALLOW_NR(__NR_pipe);
#endif
    ALLOW_NR(__NR_pipe2);
    ALLOW_NR(__NR_dup);
#ifdef __NR_dup2
    ALLOW_NR(__NR_dup2);
#endif
    ALLOW_NR(__NR_dup3);
    ALLOW_NR(__NR_fcntl);
    ALLOW_NR(__NR_poll);
    ALLOW_NR(__NR_ppoll);
#ifdef __NR_select
    ALLOW_NR(__NR_select);
#endif
    ALLOW_NR(__NR_pselect6);
#ifdef __NR_epoll_create1
    ALLOW_NR(__NR_epoll_create1);
    ALLOW_NR(__NR_epoll_ctl);
    ALLOW_NR(__NR_epoll_wait);
#endif
#ifdef __NR_eventfd2
    ALLOW_NR(__NR_eventfd2);
#endif
    ALLOW_NR(__NR_getcwd);
#ifdef __NR_chdir
    ALLOW_NR(__NR_chdir);
#endif
#ifdef __NR_fchdir
    ALLOW_NR(__NR_fchdir);
#endif
    ALLOW_NR(__NR_readlinkat);
#ifdef __NR_readlink
    ALLOW_NR(__NR_readlink);
#endif
    ALLOW_NR(__NR_unlinkat);
#ifdef __NR_unlink
    ALLOW_NR(__NR_unlink);
#endif
    ALLOW_NR(__NR_mkdirat);
#ifdef __NR_mkdir
    ALLOW_NR(__NR_mkdir);
#endif
    ALLOW_NR(__NR_renameat);
#ifdef __NR_rename
    ALLOW_NR(__NR_rename);
#endif
#ifdef __NR_renameat2
    ALLOW_NR(__NR_renameat2);
#endif
#ifdef __NR_linkat
    ALLOW_NR(__NR_linkat);
#endif
#ifdef __NR_symlinkat
    ALLOW_NR(__NR_symlinkat);
#endif
    ALLOW_NR(__NR_fchmod);
#ifdef __NR_fchmodat
    ALLOW_NR(__NR_fchmodat);
#endif
#ifdef __NR_fchmodat2
    ALLOW_NR(__NR_fchmodat2);
#endif
#ifdef __NR_ftruncate
    ALLOW_NR(__NR_ftruncate);
#endif
#ifdef __NR_truncate
    ALLOW_NR(__NR_truncate);
#endif
#ifdef __NR_utimensat
    ALLOW_NR(__NR_utimensat);
#endif
    ALLOW_NR(__NR_umask);
#ifdef __NR_fsync
    ALLOW_NR(__NR_fsync);
#endif
#ifdef __NR_fdatasync
    ALLOW_NR(__NR_fdatasync);
#endif
    ALLOW_NR(__NR_getdents64);
#ifdef __NR_getdents
    ALLOW_NR(__NR_getdents);
#endif
    ALLOW_NR(__NR_getpid);
#ifdef __NR_getppid
    ALLOW_NR(__NR_getppid);
#endif
    ALLOW_NR(__NR_gettid);
#ifdef __NR_getuid
    ALLOW_NR(__NR_getuid);
#endif
#ifdef __NR_geteuid
    ALLOW_NR(__NR_geteuid);
#endif
#ifdef __NR_getgid
    ALLOW_NR(__NR_getgid);
#endif
#ifdef __NR_getegid
    ALLOW_NR(__NR_getegid);
#endif
    ALLOW_NR(__NR_uname);
    ALLOW_NR(__NR_clock_gettime);
#ifdef __NR_clock_getres
    ALLOW_NR(__NR_clock_getres);
#endif
#ifdef __NR_gettimeofday
    ALLOW_NR(__NR_gettimeofday);
#endif
#ifdef __NR_nanosleep
    ALLOW_NR(__NR_nanosleep);
#endif
    ALLOW_NR(__NR_clock_nanosleep);
    ALLOW_NR(__NR_futex);
#ifdef __NR_sched_yield
    ALLOW_NR(__NR_sched_yield);
#endif
#ifdef __NR_sched_getaffinity
    ALLOW_NR(__NR_sched_getaffinity);
#endif
    ALLOW_NR(__NR_set_tid_address);
#ifdef __NR_set_robust_list
    ALLOW_NR(__NR_set_robust_list);
#endif
#ifdef __NR_rseq
    ALLOW_NR(__NR_rseq);
#endif
#ifdef __NR_arch_prctl
    ALLOW_NR(__NR_arch_prctl);
#endif
    ALLOW_NR(__NR_prlimit64);
#ifdef __NR_getrlimit
    ALLOW_NR(__NR_getrlimit);
#endif
    ALLOW_NR(__NR_prctl);
    ALLOW_NR(__NR_getrandom);
    ALLOW_NR(__NR_execve);
#ifdef __NR_wait4
    ALLOW_NR(__NR_wait4);
#endif
#ifdef __NR_waitid
    ALLOW_NR(__NR_waitid);
#endif
#ifdef __NR_kill
    ALLOW_NR(__NR_kill);
#endif
#ifdef __NR_tkill
    ALLOW_NR(__NR_tkill);
#endif
    ALLOW_NR(__NR_tgkill);
#ifdef __NR_fork
    ALLOW_NR(__NR_fork);
#endif
#ifdef __NR_vfork
    ALLOW_NR(__NR_vfork);
#endif
    ALLOW_NR(__NR_exit);
    ALLOW_NR(__NR_exit_group);
#ifdef __NR_memfd_create
    ALLOW_NR(__NR_memfd_create);
#endif
#undef ALLOW_NR
    (void)count;
    emit(filter, &len, BPF_RET | BPF_K, 0, 0, SECCOMP_RET_ERRNO | (EPERM & SECCOMP_RET_DATA));
    emit_install(filter, len);
}

static void install_seccomp(void) {
    if (seccomp_mode == SECCOMP_ALLOWLIST) {
        install_seccomp_allowlist();
    } else {
        install_seccomp_denylist();
    }
}

struct outcome {
    int kind;
    int value;
};

static int wait_status(int status) {
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return 125;
}

static int run_child(int probe, const char *program, char **exec_argv, int report_fd) {
    drop_capabilities();
    if (probe) {
        install_seccomp();
        _exit(0);
    }
    pid_t program_pid = fork();
    if (program_pid < 0) die("fork program");
    if (program_pid == 0) {
        if (report_fd >= 0) close(report_fd);
        install_seccomp();
        write_ready();
        if (chdir("/work") < 0) die("chdir /work");
        execv(program, exec_argv);
        die("execv");
    }
    int status = 0;
    for (;;) {
        pid_t done = waitpid(-1, &status, 0);
        if (done < 0) {
            if (errno == EINTR) continue;
            die("waitpid program");
        }
        if (done == program_pid) break;
    }
    struct outcome result = {0, 0};
    if (WIFEXITED(status)) {
        result.kind = 0;
        result.value = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        result.kind = 1;
        result.value = WTERMSIG(status);
    } else {
        result.kind = 0;
        result.value = 125;
    }
    if (report_fd >= 0) write_all(report_fd, (const char *)&result, sizeof(result));
    _exit(0);
}

static int enter_sandbox(const char *workspace, long cpu_sec, long mem_kb, long file_bytes, long nproc, long resident_kb,
                         const char *cgroup_root, int probe, const char *program, char **exec_argv) {
    if (!probe) setup_cgroup(cgroup_root, resident_kb, nproc);
    enter_user_namespace();
    build_root(workspace);
    apply_limits(cpu_sec, mem_kb, file_bytes, nproc);
    int report[2];
    if (pipe(report) < 0) die("pipe outcome");
    if (fcntl(report[0], F_SETFD, FD_CLOEXEC) < 0 || fcntl(report[1], F_SETFD, FD_CLOEXEC) < 0)
        die("fcntl outcome");
    int sync_pipe[2] = {-1, -1};
    if (cgroup_parent_fd >= 0 && pipe2(sync_pipe, O_CLOEXEC) < 0) die("pipe cgroup sync");
    pid_t pid = fork();
    if (pid < 0) die("fork");
    if (pid == 0) {
        close(report[0]);
        if (cgroup_parent_fd >= 0) {
            close(sync_pipe[1]);
            char token = 0;
            if (read(sync_pipe[0], &token, 1) != 1) die("cgroup sync");
            close(sync_pipe[0]);
            close(cgroup_parent_fd);
            cgroup_parent_fd = -1;
            cgroup_name[0] = '\0';
        }
        return run_child(probe, program, exec_argv, report[1]);
    }
    close(report[1]);
    if (cgroup_parent_fd >= 0) {
        close(sync_pipe[0]);
        cgroup_attach(pid);
        char token = 1;
        if (write(sync_pipe[1], &token, 1) != 1) die("cgroup sync");
        close(sync_pipe[1]);
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) die("waitpid");
    }
    cleanup_cgroup();
    struct outcome result;
    ssize_t got = read(report[0], &result, sizeof(result));
    close(report[0]);
    if (got == (ssize_t)sizeof(result)) {
        if (result.kind == 1) {
            signal(result.value, SIG_DFL);
            kill(getpid(), result.value);
            return 128 + result.value;
        }
        return result.value;
    }
    if (WIFSIGNALED(status)) {
        int sig = WTERMSIG(status);
        signal(sig, SIG_DFL);
        kill(getpid(), sig);
        return 128 + sig;
    }
    return wait_status(status);
}

static long parse_long(const char *value, long fallback) {
    if (value == NULL || *value == '\0') return fallback;
    char *end = NULL;
    long parsed = strtol(value, &end, 10);
    if (end == value || *end != '\0') return fallback;
    return parsed;
}

int main(int argc, char **argv) {
    if (fcntl(3, F_GETFD) >= 0) {
        status_fd = 3;
        (void)fcntl(3, F_SETFD, FD_CLOEXEC);
    }
    int probe = 0;
    const char *workspace = NULL;
    const char *program = NULL;
    long cpu_sec = -1, mem_kb = -1, file_bytes = -1, nproc = -1, resident_kb = -1;
    const char *cgroup_root = NULL;
    int index = 1;
    for (; index < argc; index++) {
        if (strcmp(argv[index], "--") == 0) {
            index++;
            break;
        } else if (strcmp(argv[index], "--probe") == 0) {
            probe = 1;
        } else if (strcmp(argv[index], "--workspace") == 0 && index + 1 < argc) {
            workspace = argv[++index];
        } else if (strcmp(argv[index], "--program") == 0 && index + 1 < argc) {
            program = argv[++index];
        } else if (strcmp(argv[index], "--memory-kb") == 0 && index + 1 < argc) {
            mem_kb = parse_long(argv[++index], -1);
        } else if (strcmp(argv[index], "--cpu-seconds") == 0 && index + 1 < argc) {
            cpu_sec = parse_long(argv[++index], -1);
        } else if (strcmp(argv[index], "--file-bytes") == 0 && index + 1 < argc) {
            file_bytes = parse_long(argv[++index], -1);
        } else if (strcmp(argv[index], "--process-count") == 0 && index + 1 < argc) {
            nproc = parse_long(argv[++index], -1);
        } else if (strcmp(argv[index], "--resident-kb") == 0 && index + 1 < argc) {
            resident_kb = parse_long(argv[++index], -1);
        } else if (strcmp(argv[index], "--cgroup-root") == 0 && index + 1 < argc) {
            cgroup_root = argv[++index];
        } else if (strcmp(argv[index], "--seccomp") == 0 && index + 1 < argc) {
            const char *mode = argv[++index];
            if (strcmp(mode, "allowlist") == 0) {
                seccomp_mode = SECCOMP_ALLOWLIST;
            } else if (strcmp(mode, "denylist") == 0) {
                seccomp_mode = SECCOMP_DENYLIST;
            } else {
                errno = EINVAL;
                report("unknown --seccomp mode");
                return 2;
            }
        } else {
            errno = EINVAL;
            report("unknown argument");
            return 2;
        }
    }
    if (probe) return enter_sandbox(NULL, -1, -1, -1, -1, -1, NULL, 1, NULL, NULL);
    if (workspace == NULL || program == NULL) {
        errno = EINVAL;
        report("missing --workspace or --program");
        return 2;
    }
    char *exec_argv[MAX_ARGS];
    int exec_count = 0;
    exec_argv[exec_count++] = (char *)program;
    for (int i = index; i < argc && exec_count < MAX_ARGS - 1; i++) exec_argv[exec_count++] = argv[i];
    exec_argv[exec_count] = NULL;
    return enter_sandbox(workspace, cpu_sec, mem_kb, file_bytes, nproc, resident_kb, cgroup_root, 0, program, exec_argv);
}

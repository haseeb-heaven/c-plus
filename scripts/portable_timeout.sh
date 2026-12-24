# shellcheck shell=sh
# Portable `timeout` for POSIX sh scripts.
#
# macOS ships no timeout(1). Source this file after a script has fixed its
# PATH; it defines a `timeout` shell function only when no native timeout
# binary is available. The function implements the subset of GNU timeout(1)
# used by this repository:
#
#   timeout [-k <kill-after-seconds>] <seconds> <command> [args...]
#
# It exits 124 when the time limit expires and otherwise returns the
# command's exit status. Backends, in order: coreutils timeout(1) (when
# present), gtimeout(1), then Perl alarm(). If none exists it fails closed
# with status 125 instead of running the command unbounded.

_portable_timeout_perl='
my $secs = shift @ARGV;
my $kill_after = shift @ARGV;
if (!defined $secs || $secs !~ /^[0-9]+$/) {
    print STDERR "portable_timeout: invalid duration\n";
    exit 125;
}
$kill_after = 0 if !defined($kill_after) || $kill_after eq "" || $kill_after !~ /^[0-9]+$/;
my $pid = fork();
if (!defined $pid) {
    print STDERR "portable_timeout: fork failed: $!\n";
    exit 125;
}
if ($pid == 0) {
    exec { $ARGV[0] } @ARGV;
    exit 127;
}
$SIG{ALRM} = sub {
    kill "TERM", $pid;
    if ($kill_after > 0) {
        sleep $kill_after;
    }
    kill "KILL", $pid;
    waitpid($pid, 0);
    exit 124;
};
alarm($secs);
waitpid($pid, 0);
alarm(0);
my $status = $?;
if (($status & 127) == 0) {
    exit($status >> 8);
}
exit(128 + ($status & 127));
'

if [ "${PORTABLE_TIMEOUT_FORCE_FALLBACK:-0}" = "1" ] || ! command -v timeout >/dev/null 2>&1; then
    timeout() {
        _pt_kill=
        if [ "${1:-}" = "-k" ]; then
            _pt_kill=${2:-}
            shift 2
        fi
        _pt_secs=${1:-}
        shift
        if command -v gtimeout >/dev/null 2>&1; then
            if [ -n "$_pt_kill" ]; then
                gtimeout -k "$_pt_kill" "$_pt_secs" "$@"
            else
                gtimeout "$_pt_secs" "$@"
            fi
            return $?
        fi
        if command -v perl >/dev/null 2>&1; then
            perl -e "$_portable_timeout_perl" "$_pt_secs" "$_pt_kill" "$@"
            return $?
        fi
        echo "portable_timeout: no timeout, gtimeout or perl; refusing unbounded run" >&2
        return 125
    }
fi

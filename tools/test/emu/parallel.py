# Shared by the *_diff.py and *_selftest.py emulator tests: runs a test in several processes at idle priority, so the
# machine stays usable. "-j N" on the command line sets their number (default 2; -j 1 runs everything in one process).
# Import it before reading sys.argv: it takes -j out. Every worker walks the same list of cases and runs those for which
# mine() is true, so random parameters must be drawn before asking. The test calls run(main, report): main() returns
# (collections.Counter, ok), report(counts, ok) prints the summary of the summed results.
import collections, gc, json, os, subprocess, sys

import unicorn

JOBS = 2
if '-j' in sys.argv:
    _at = sys.argv.index('-j')
    JOBS = int(sys.argv[_at + 1])
    del sys.argv[_at:_at + 2]
SHARD = os.environ.get('DIFF_SHARD')            # "k/n" in a worker process
_K, _N = (int(v) for v in SHARD.split('/')) if SHARD else (0, 1)
LOW_PRIORITY = getattr(subprocess, 'IDLE_PRIORITY_CLASS', 0)    # Windows "Low"
_case = 0


# The tests make an emulator per trial, and these hold reference cycles. The collector does not see the memory behind
# them, so left alone one process grows to well over 1 GB; collect after every few.
_made = 0
_init = unicorn.Uc.__init__


def _collecting_init(self, *args, **kwargs):
    global _made
    _made += 1
    if _made % 8 == 0:
        gc.collect()
    _init(self, *args, **kwargs)


unicorn.Uc.__init__ = _collecting_init


def mine():
    """True when the next case is this process's: the cases are dealt out in turn."""
    global _case
    _case += 1
    return _case % _N == _K


def _workers():
    cmd = [sys.executable, '-I', os.path.abspath(sys.argv[0])] + sys.argv[1:] + ['-j', '1']
    started = [subprocess.Popen(cmd, stdout=subprocess.PIPE, text=True, creationflags=LOW_PRIORITY,
                                env=dict(os.environ, DIFF_SHARD='%d/%d' % (k, JOBS))) for k in range(JOBS)]
    counts, ok = collections.Counter(), True
    for worker in started:
        finished = False
        for line in worker.communicate()[0].splitlines():
            if line.startswith('SHARD '):
                part, part_ok = json.loads(line[6:])
                counts.update(part)
                ok, finished = ok and part_ok, True
            else:
                print(line)
        if not finished:
            print('a worker stopped before its end (exit %s)' % worker.returncode)
            ok = False
    return counts, ok


def run(main, report):
    """Runs the test (in workers, or here) and exits with 0 when everything passed."""
    if SHARD:
        counts, ok = main()
        print('SHARD ' + json.dumps([counts, ok]))
    else:
        counts, ok = _workers() if JOBS > 1 else main()
        report(counts, ok)
        if not ok:
            print('FAILED')            # counts of 0 alone would read like a pass
    sys.exit(0 if ok else 1)

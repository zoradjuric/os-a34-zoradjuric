#include "kernel/types.h"
#include "user/user.h"

#define MAXTHREAD 8
#define STACK_SIZE 8192

enum tstate { T_FREE, T_RUNNABLE, T_RUNNING, T_EXITED };

struct context {
  uint64 ra, sp;
  uint64 s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11;
};

struct mutex {
  int locked;
};

struct thread {
  enum tstate state;
  struct context ctx;
  void (*fn)(void *);
  void *arg;
  char stack[STACK_SIZE] __attribute__((aligned(16)));
};

static struct thread threads[MAXTHREAD];
static int cur;

void thread_switch(struct context *old, struct context *new);
void thread_yield(void);
void thread_exit(void) __attribute__((noreturn));

void
thread_init(void)
{
  for (int i = 0; i < MAXTHREAD; i++)
    threads[i].state = T_FREE;
  threads[0].state = T_RUNNING;
  cur = 0;
}

static void
thread_start(void)
{
  struct thread *t = &threads[cur];
  t->fn(t->arg);
  thread_exit();
}

int
thread_create(void (*fn)(void *), void *arg)
{
  for (int i = 1; i < MAXTHREAD; i++) {
    if (threads[i].state == T_FREE) {
      struct thread *t = &threads[i];
      memset(&t->ctx, 0, sizeof(t->ctx));
      t->fn = fn;
      t->arg = arg;
      t->ctx.ra = (uint64)thread_start;
      t->ctx.sp = ((uint64)t->stack + STACK_SIZE) & ~15UL;
      t->state = T_RUNNABLE;
      return i;
    }
  }
  return -1;
}

// switch to next runnable thread after cur; returns 1 if switched.
static void
schedule(void)
{
  for (int k = 1; k < MAXTHREAD; k++) {
    int n = (cur + k) % MAXTHREAD;
    if (threads[n].state == T_RUNNABLE) {
      int old = cur;
      if (threads[old].state == T_RUNNING)
        threads[old].state = T_RUNNABLE;
      threads[n].state = T_RUNNING;
      cur = n;
      thread_switch(&threads[old].ctx, &threads[n].ctx);
      return;
    }
  }
}

void
thread_yield(void)
{
  schedule();
}

void
thread_exit(void)
{
  if (cur == 0)
    exit(0);
  threads[cur].state = T_EXITED;
  schedule();
  // nothing runnable (should not happen: thread 0 is always alive)
  exit(0);
}

int
thread_join(int tid)
{
  if (tid < 0 || tid >= MAXTHREAD || tid == cur)
    return -1;
  if (threads[tid].state == T_FREE)
    return -1;
  while (threads[tid].state != T_EXITED)
    thread_yield();
  threads[tid].state = T_FREE;
  return 0;
}

int
thread_self(void)
{
  return cur;
}

void
mutex_lock(struct mutex *m)
{
  while (__sync_lock_test_and_set(&m->locked, 1) != 0)
    thread_yield();
}

void
mutex_unlock(struct mutex *m)
{
  __sync_lock_release(&m->locked);
}

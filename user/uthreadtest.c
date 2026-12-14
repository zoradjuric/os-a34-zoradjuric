#include "kernel/types.h"
#include "user/user.h"

struct mutex {
  int locked;
};
void thread_init(void);
int thread_create(void (*fn)(void *), void *arg);
void thread_yield(void);
void thread_exit(void) __attribute__((noreturn));
int thread_join(int tid);
int thread_self(void);
void mutex_lock(struct mutex *m);
void mutex_unlock(struct mutex *m);

static struct mutex m;
static int counter;

static void
worker(void *arg)
{
  int id = (int)(uint64)arg;
  for (int i = 0; i < 5; i++) {
    printf("thread %d (self=%d) step %d\n", id, thread_self(), i);
    mutex_lock(&m);
    int c = counter;
    thread_yield();
    counter = c + 1;
    mutex_unlock(&m);
    thread_yield();
  }
}

static void
quick(void *arg)
{
  printf("quick %d\n", (int)(uint64)arg);
}

int
main(void)
{
  thread_init();
  int t[3];
  for (int i = 0; i < 3; i++)
    t[i] = thread_create(worker, (void *)(uint64)(i + 1));
  printf("created %d %d %d\n", t[0], t[1], t[2]);
  for (int i = 0; i < 3; i++)
    thread_join(t[i]);
  printf("counter=%d (expect 15)\n", counter);
  int q = thread_create(quick, (void *)7);
  thread_join(q);
  printf("join self=%d bad=%d\n", thread_join(0), thread_join(5));
  int n = 0;
  for (int i = 0; i < 10; i++)
    if (thread_create(quick, 0) >= 0)
      n++;
  printf("created %d extra (expect 7)\n", n);
  for (int i = 1; i < 8; i++)
    thread_join(i);
  printf("done\n");
  exit(0);
}

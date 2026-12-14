#include "kernel/types.h"
#include "kernel/vmstat.h"
#include "user/user.h"

static void
show(char *tag)
{
  struct vmstat st;
  if (vmstat(&st) < 0) {
    printf("vmstat failed\n");
    exit(1);
  }
  printf("%s: sz=%ld resident=%ld lazy=%ld ptpages=%ld free=%ld\n", tag, st.sz,
         st.resident, st.lazy, st.ptpages, st.freepages);
  if (st.resident + st.lazy != (st.sz + 4095) / 4096)
    printf("  BAD: resident+lazy != pages\n");
}

int
main(void)
{
  show("start");
  char *p = sbrk(10 * 4096);
  show("after sbrk");
  p[0] = 1;
  p[5 * 4096] = 1;
  show("after touch");
  if (vmstat((struct vmstat *)0xffffffff00) != -1)
    printf("bad pointer not rejected\n");
  exit(0);
}

#include <unistd.h>

#ifdef FORK_COUNT
static int max_fork_count = FORK_COUNT;
#else
static int max_fork_count = 100;
#endif

extern "C" pid_t __real_fork(void);

extern "C" pid_t __wrap_fork(void)
{
  if (max_fork_count--)
    return __real_fork();
  return -1;
}

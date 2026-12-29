#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "file.h"
#include "proc.h"

int
mutexalloc(struct file **f)
{
  struct sleeplock *lk;
  *f = 0;

  if ((*f = filealloc()) == 0) {
    printk("mutexalloc: pid=%d filealloc failed\n", myproc()->pid);
    return -1;
  }

  if ((lk = (struct sleeplock *)kalloc()) == 0) {
    printk("mutexalloc: pid=%d kalloc failed\n", myproc()->pid);
    fileclose(*f);
    *f = 0;
    return -1;
  }

  initsleeplock(lk, "mutex");
  printk("mutexalloc: pid=%d kalloc lock=%p\n", myproc()->pid, lk);

  (*f)->type = FD_MUTEX;
  (*f)->readable = 0;
  (*f)->writable = 0;
  (*f)->mutex = lk;

  printk("mutexalloc: pid=%d file=%p lock=%p\n",
         myproc()->pid, *f, lk);
  return 0;
}

void
mutexclose(struct sleeplock *lk)
{
  if (lk == 0)
    return;

  if (holdingsleep(lk)) {
    printk("mutexclose: pid=%d autounlock lock=%p\n",
           myproc()->pid, lk);
    releasesleep(lk);
  }

  printk("mutexclose: pid=%d kfree lock=%p\n", myproc()->pid, lk);
  kfree(lk);
}

int
mutexlock(struct file *f)
{
  if(f == 0 || f->type != FD_MUTEX || f->mutex == 0)
    return -1;

  if (holdingsleep(f->mutex)) {
    printk("mutex_lock: pid=%d lock=%p already held\n",
           myproc()->pid, f->mutex);
    return -1;
  }

  printk("mutex_lock: pid=%d lock=%p acquire\n",
         myproc()->pid, f->mutex);
  acquiresleep(f->mutex);
  printk("mutex_lock: pid=%d lock=%p acquired\n",
         myproc()->pid, f->mutex);
  return 0;
}

int
mutexunlock(struct file *f)
{
  if (f == 0 || f->type != FD_MUTEX || f->mutex == 0)
    return -1;

  if (!holdingsleep(f->mutex)) {
    printk("mutex_unlock: pid=%d lock=%p not owner\n",
           myproc()->pid, f->mutex);
    return -1;
  }

  printk("mutex_unlock: pid=%d lock=%p release\n",
         myproc()->pid, f->mutex);
  releasesleep(f->mutex);
  return 0;
}

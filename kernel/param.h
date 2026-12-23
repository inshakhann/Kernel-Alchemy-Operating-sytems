#define NPROC       64                // maximum number of processes
#define NCPU        8                 // maximum number of CPUs
#define NOFILE      16                // open files per process
#define NFILE       100               // open files per system
#define NINODE      50                // maximum number of active i-nodes
#define NDEV        10                // maximum major device number
#define ROOTDEV     1                 // device number of file system root disk
#define MAXARG      32                // max exec arguments
#define MAXOPBLOCKS 10                // max # of blocks any FS op writes
#define LOGBLOCKS   (MAXOPBLOCKS * 3) // max data blocks in on-disk log
#define NBUF        (MAXOPBLOCKS * 3) // size of disk block cache
#define FSSIZE      4000              // KALCHEMY[F8] Room for UI tools and files.
#define MAXPATH     128               // maximum file path name
#define USERSTACK   1                 // user stack pages

// KALCHEMY[F5] priority scheduler range: 0 = highest priority, 9 = lowest
#define PRIO_MAX     9
#define PRIO_DEFAULT 5

// KALCHEMY[F14] High 0-2, medium 3-6, low 7-9.
#define NQUEUE 3
#define PRIO_QUEUE(p) ((p) < 3 ? 0 : (p) < 7 ? 1 : 2)
#define AGE_TICKS 51

// KALCHEMY[F7] Optional event groups. All off at boot.
#define KLOG_LIFE    1   // process lifecycle: alloc/fork/exit/reap
#define KLOG_SCHED   2   // every scheduler dispatch (very noisy)
#define KLOG_STATE   4   // sleep / wakeup / yield state transitions (noisy)

// KALCHEMY[F8] Console mode bits.
#define RAW 1
#define NONBLOCK 2

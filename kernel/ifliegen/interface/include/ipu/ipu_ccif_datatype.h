#ifndef _IPU_CCIF_DATATYPE_H_
#define _IPU_CCIF_DATATYPE_H_

typedef struct lfw_ccif_control_s lfw_ccif_control_t;
typedef struct lfw_ccif_dev_s lfw_ccif_dev_t;
typedef struct _lfw_perf_tuning lfw_perf_tuning;


struct lfw_ccif_control_s
{
    volatile unsigned int cpu2risc_irq_set;
    volatile unsigned int cpu2risc_irq_clr;
    volatile unsigned int cpu2risc_irq_sts;
    volatile unsigned int risc2cpu_irq_set;
    volatile unsigned int risc2cpu_irq_clr;
    volatile unsigned int risc2cpu_irq_sts;
};

typedef struct lfw_ccif_control_s lfw_ccif_control_t;

typedef struct
{
    volatile unsigned int preempted;
    volatile unsigned int status;
} sched_struct;

struct _lfw_perf_tuning
{
    volatile unsigned int mode;
    volatile unsigned int max_preempt_cnt;
    sched_struct sched[2];
};

typedef struct _lfw_perf_tuning lfw_perf_tuning;

struct lfw_ccif_dev_s
{
    lfw_ccif_control_t *p_ctrl;
    lfw_perf_tuning *p_perf_tuning;
};

typedef struct lfw_ccif_dev_s lfw_ccif_dev_t;

#endif
